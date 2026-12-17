/// \file FileReader.c
/// Implementation of FileReader.

#include "FileReader.h"

#include "GrowableBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#if !defined(MAP_ANONYMOUS) && defined(MAP_ANON)
#define MAP_ANONYMOUS MAP_ANON
#endif

/// Initial buffer size for reading non-seekable file descriptors.
#define INITIAL_BUFFER_SIZE 4096

/// Regular files at least this large are mapped when FILE_READER_ALLOW_MMAP is passed. Below
/// this, copying a file is cheaper than creating and destroying a mapping.
#define MMAP_MIN_SIZE (16 * 1024)

/// A memory-mapped file, registered so that the fault handler can name it.
struct MappedFile {
  /// The next registered file.
  struct MappedFile *next;
  /// Start of the mapping.
  char *base;
  /// Size of the mapping in bytes, a whole number of pages.
  size_t size;
  /// The file's name, owned.
  char *name;
};
typedef struct MappedFile MappedFile;

/// All files currently mapped. Read by the fault handler, so every change to the list is followed
/// by a signal fence: the handler must never see a node that is not filled in yet, or one that is
/// being freed.
static MappedFile *s_mappedFiles;

/// Whether the fault handler is currently installed.
static volatile sig_atomic_t s_faultHandlerInstalled;

/// The SIGBUS disposition that was in place before the fault handler was installed.
static struct sigaction s_prevSigbusAction;

/// Whether s_prevSigbusAction was a handler installed with SA_RESETHAND that has been called, so
/// that the previous disposition is now SIG_DFL.
static volatile sig_atomic_t s_prevSigbusReset;

/// Unregisters a mapped file and unmaps it. Used as the BufferZ destructor.
///
/// \param buffer the buffer being destroyed (unused).
/// \param context the MappedFile.
static void FileReader_unmap(const BufferZ *buffer, void *context) {
  (void)buffer;
  MappedFile *mf = (MappedFile *)context;

  for (MappedFile **p = &s_mappedFiles; *p; p = &(*p)->next) {
    if (*p == mf) {
      *p = mf->next;
      break;
    }
  }
  // Unlink the node before it is unmapped and freed.
  atomic_signal_fence(memory_order_seq_cst);
  munmap(mf->base, mf->size);
  free(mf->name);
  free(mf);
}

/// Memory-maps a regular file of known size, followed by a zero byte.
///
/// The file is mapped privately on top of an anonymous reservation one byte larger than the
/// file, rounded up to whole pages. The zero after the file is then written explicitly. If it
/// falls inside the file's last page, the write gives this process a private copy of that page,
/// so the zero stays put even if the file grows later. If the file size is a multiple of the page
/// size, it falls in the anonymous page after the file, which is private already.
///
/// The file is registered before its pages are touched, so the fault handler can name it if it
/// has been truncated in the meantime.
///
/// \param fd the file descriptor of a regular file.
/// \param fileSize the size of the file, greater than 0.
/// \param name the name to register, or NULL.
/// \param buffer the BufferZ to initialize.
/// \return true on success, false if the file could not be mapped.
static bool FileReader_mapFd(int fd, size_t fileSize, const char *name, BufferZ *buffer) {
  long pageSize = sysconf(_SC_PAGESIZE);
  if (pageSize <= 0)
    return false;

  size_t mapSize = (fileSize / (size_t)pageSize + 1) * (size_t)pageSize;
  char *base = mmap(NULL, mapSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (base == MAP_FAILED)
    return false;
  if (mmap(base, fileSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED, fd, 0) == MAP_FAILED) {
    munmap(base, mapSize);
    return false;
  }

  MappedFile *mf = xmalloc(sizeof(MappedFile));
  mf->base = base;
  mf->size = mapSize;
  mf->name = xstrdup(name ? name : "<unnamed file>");
  mf->next = s_mappedFiles;
  s_mappedFiles = mf;
  // Make the filled-in node visible to the fault handler before the mapping is touched below.
  atomic_signal_fence(memory_order_seq_cst);

  base[fileSize] = '\0';
  // The buffer is never written again. If making it read-only fails, it is still usable.
  (void)mprotect(base, mapSize, PROT_READ);

  BufferZ_init(buffer, base, base + fileSize, FileReader_unmap, mf);
  return true;
}

/// Copies a regular file of known size into a heap buffer.
///
/// The file is read from offset 0 with pread(), so the descriptor's position does not matter and
/// is not changed. If the file shrinks while it is being read, the buffer ends where EOF was
/// found; if it grows, the extra data is not read.
///
/// \param fd the file descriptor of a regular file.
/// \param fileSize the size of the file reported by fstat().
/// \param buffer the BufferZ to initialize.
/// \return true on success, false on a read error.
static bool FileReader_copyRegularFd(int fd, size_t fileSize, BufferZ *buffer) {
  char *data = xmalloc(fileSize + 1);
  size_t total = 0;

  while (total < fileSize) {
    ssize_t n = pread(fd, data + total, fileSize - total, (off_t)total);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      int savedErrno = errno;
      free(data);
      errno = savedErrno;
      return false;
    }
    if (n == 0)
      break; // The file was truncated while being read.
    total += (size_t)n;
  }

  data[total] = '\0';
  BufferZ_init(buffer, data, data + total, BufferZ_standardMallocDestructor, NULL);
  return true;
}

/// Reads a descriptor of unknown size until EOF.
///
/// \param fd the file descriptor.
/// \param positional if true, read with pread() from offset 0, leaving the position unchanged;
///   otherwise read with read() from the current position.
/// \param buffer the BufferZ to initialize.
/// \return true on success, false on a read error.
static bool FileReader_copyUnsizedFd(int fd, bool positional, BufferZ *buffer) {
  GrowableBuffer gb;
  // Room for the first read and the terminator, so the loop doesn't reallocate right away.
  GrowableBuffer_init(&gb, INITIAL_BUFFER_SIZE + 1);

  for (;;) {
    // Leave room for the terminator.
    GrowableBuffer_ensureCapacity(&gb, gb.used + INITIAL_BUFFER_SIZE + 1);
    char *dest = gb.data + gb.used;
    size_t room = gb.capacity - gb.used - 1;
    ssize_t n = positional ? pread(fd, dest, room, (off_t)gb.used) : read(fd, dest, room);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      int savedErrno = errno;
      GrowableBuffer_done(&gb);
      errno = savedErrno;
      return false;
    }
    if (n == 0)
      break;
    gb.used += (size_t)n;
  }

  gb.data[gb.used] = '\0';
  size_t size = gb.used;
  char *data = GrowableBuffer_steal(&gb);
  BufferZ_init(buffer, data, data + size, BufferZ_standardMallocDestructor, NULL);
  return true;
}

bool FileReader_readFd(int fd, const char *name, unsigned flags, BufferZ *buffer) {
  assert(buffer && "buffer must not be NULL");

  if (fd < 0) {
    errno = EBADF;
    return false;
  }

  struct stat st;
  if (fstat(fd, &st) != 0)
    return false;

  // A regular file whose size is reported as 0 may still have contents (/proc files, for
  // example), so it is read until EOF.
  if (S_ISREG(st.st_mode) && st.st_size > 0) {
    if ((uintmax_t)st.st_size >= SIZE_MAX / 2) {
      errno = EFBIG;
      return false;
    }
    size_t fileSize = (size_t)st.st_size;
    if ((flags & FILE_READER_ALLOW_MMAP) && fileSize >= MMAP_MIN_SIZE &&
        FileReader_mapFd(fd, fileSize, name, buffer))
      return true;
    return FileReader_copyRegularFd(fd, fileSize, buffer);
  }

  return FileReader_copyUnsizedFd(fd, S_ISREG(st.st_mode), buffer);
}

bool FileReader_readPath(const char *path, unsigned flags, BufferZ *buffer) {
  assert(buffer && "buffer must not be NULL");

  if (!path) {
    errno = EINVAL;
    return false;
  }

  int fd;
  do {
    fd = open(path, O_RDONLY);
  } while (fd < 0 && errno == EINTR);
  if (fd < 0)
    return false;

  bool result = FileReader_readFd(fd, path, flags, buffer);
  int savedErrno = errno;
  close(fd);
  errno = savedErrno;
  return result;
}

const char *FileReader_findMappedFile(const void *addr) {
  // Compare integers: relational comparison of pointers into different objects is undefined.
  uintptr_t a = (uintptr_t)addr;
  for (const MappedFile *mf = s_mappedFiles; mf; mf = mf->next) {
    if (a - (uintptr_t)mf->base < mf->size)
      return mf->name;
  }
  return NULL;
}

/// Writes a string to stderr using only async-signal-safe calls.
///
/// \param s the string to write.
static void FileReader_writeStderr(const char *s) {
  size_t len = strlen(s);
  while (len) {
    ssize_t n = write(STDERR_FILENO, s, len);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return;
    }
    s += n;
    len -= (size_t)n;
  }
}

/// Passes a SIGBUS that is not a fault in a mapped file on to the previous disposition.
///
/// A previous handler function is called directly, with the original signal information; if it
/// was installed with SA_RESETHAND, the previous disposition becomes SIG_DFL from then on, while
/// this handler stays installed. A signal sent with kill() that was ignored is dropped. Otherwise
/// the default action must run, and it terminates the process: SIG_DFL is reinstated, and a signal
/// sent with kill() is raised again, while a fault happens again when the handler returns and the
/// faulting instruction is re-executed. A fault is never ignored, since that would re-execute the
/// instruction forever (Linux terminates the process in that case too).
///
/// \param sig the signal number, SIGBUS.
/// \param info details of the signal.
/// \param ucontext the interrupted context.
/// \param isFault whether the signal was caused by a memory access.
static void FileReader_passOnSigbus(int sig, siginfo_t *info, void *ucontext, bool isFault) {
  const struct sigaction *prev = &s_prevSigbusAction;

  // SIG_DFL and SIG_IGN may be combined with SA_SIGINFO, so check for them first.
  if (!s_prevSigbusReset && prev->sa_handler != SIG_DFL && prev->sa_handler != SIG_IGN) {
    if (prev->sa_flags & SA_RESETHAND)
      s_prevSigbusReset = 1;
    if (prev->sa_flags & SA_SIGINFO)
      prev->sa_sigaction(sig, info, ucontext);
    else
      prev->sa_handler(sig);
    return;
  }

  if (!isFault && !s_prevSigbusReset && prev->sa_handler == SIG_IGN)
    return;

  struct sigaction dfl;
  memset(&dfl, 0, sizeof(dfl));
  dfl.sa_handler = SIG_DFL;
  sigemptyset(&dfl.sa_mask);
  sigaction(SIGBUS, &dfl, NULL);
  s_faultHandlerInstalled = 0;
  if (!isFault)
    raise(sig);
}

/// The SIGBUS handler installed by FileReader_installMmapFaultHandler().
///
/// A memory fault in a mapped file is reported and terminates the process. Anything else is
/// passed on with FileReader_passOnSigbus().
///
/// \param sig the signal number, SIGBUS.
/// \param info details of the signal.
/// \param ucontext the interrupted context.
static void FileReader_onSigbus(int sig, siginfo_t *info, void *ucontext) {
  bool isFault =
      info->si_code == BUS_ADRALN || info->si_code == BUS_ADRERR || info->si_code == BUS_OBJERR;
#ifdef __APPLE__
  // Darwin gives a SIGBUS sent with kill() or raise() the code of a fault, BUS_ADRALN; only its
  // null address tells it apart. No fault has that address: an access to address 0 is a SIGSEGV.
  if (!info->si_addr)
    isFault = false;
#endif

  if (isFault) {
    const char *name = FileReader_findMappedFile(info->si_addr);
    if (name) {
      FileReader_writeStderr("fatal error: ");
      FileReader_writeStderr(name);
      FileReader_writeStderr(": file was truncated or could not be read while in use\n");
      _exit(1);
    }
  }

  FileReader_passOnSigbus(sig, info, ucontext, isFault);
}

bool FileReader_installMmapFaultHandler(void) {
  if (s_faultHandlerInstalled)
    return true;

  struct sigaction prev;
  if (sigaction(SIGBUS, NULL, &prev) != 0)
    return false;

  // Take over the previous action's mask and the flags that don't concern the calling
  // convention. A previous handler called from this one then runs with the mask, stack and
  // deferral it asked for, and system calls interrupted by an unrelated SIGBUS behave as before.
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_sigaction = FileReader_onSigbus;
  sa.sa_flags = SA_SIGINFO | (prev.sa_flags & (SA_RESTART | SA_ONSTACK | SA_NODEFER));
  // An ignored SIGBUS never interrupted anything; restart what can be restarted.
  if (!(prev.sa_flags & SA_SIGINFO) && prev.sa_handler == SIG_IGN)
    sa.sa_flags |= SA_RESTART;
  sa.sa_mask = prev.sa_mask;
  s_prevSigbusReset = 0;
  if (sigaction(SIGBUS, &sa, &s_prevSigbusAction) != 0)
    return false;
  s_faultHandlerInstalled = 1;
  return true;
}
