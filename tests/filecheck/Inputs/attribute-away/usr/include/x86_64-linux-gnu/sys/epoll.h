/* As glibc's on x86-64, where the structure is packed. */
#ifndef _SYS_EPOLL_H
#define _SYS_EPOLL_H 1
#include <features.h>
typedef union epoll_data {
  void *ptr;
  unsigned long u64;
} epoll_data_t;
struct epoll_event {
  unsigned events;
  epoll_data_t data;
} __attribute__ ((__packed__));
#endif
