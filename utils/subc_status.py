"""
subc_status.py - how a run of subc ended: whether it is an end that subc has, or a crash or the
report of a sanitizer, which must not pass for the error that a test expects; and which lines of
what it wrote are its diagnostics, and which are something else, such as that report.

Shared by the scripts that run subc; not a program. It needs Python 3.8 or later.
"""

import re
import signal

# The statuses with which subc ends: 0, and 1 after any error (see main() in src/subc.c).
SUBC_STATUSES = (0, 1)
# The status with which a build with sanitizers ends after a report, once the environment has been
# through set_sanitizer_status(). By default it is 1, that of an ordinary error.
SANITIZER_STATUS = 86

# The lines that subc writes for a diagnostic (see src/SourceMgr.c), but for the source lines: where
# its file is included, before it; its own; its notes, after it, some without a location; and the
# marker below the source line of each.
INCLUDED_RE = re.compile(r"In file included from .+:\d+:")
HEAD_RE = re.compile(r"(?:.+:\d+:\d+: |<unknown>: )?(?:fatal error|error|warning): .*")
NOTE_RE = re.compile(r"(?:.+:\d+:\d+: )?note: .*")
MARKER_RE = re.compile(r"[ ~]*\^[ ~]*")


def set_sanitizer_status(env):
    """Make the sanitizers of the programs started in the environment env end them with
    SANITIZER_STATUS. The other options that env has for them stay. (A sanitizer that goes on after
    its report, as UBSan does without -fno-sanitize-recover, does not change the status.)"""
    for name in ("ASAN_OPTIONS", "LSAN_OPTIONS", "UBSAN_OPTIONS"):
        env[name] = (env[name] + ":" if env.get(name) else "") + f"exitcode={SANITIZER_STATUS}"


def abnormal_end(status):
    """How subc ended, if not with one of SUBC_STATUSES, else None. The status is negative for a
    signal, as that of the module subprocess, or 128 more than the signal, as that of a shell."""
    if status in SUBC_STATUSES:
        return None
    if status == SANITIZER_STATUS:
        return f"status {status}, that of a sanitizer's report"
    number = -status if status < 0 else status - 128
    kind = "signal" if status < 0 else "status"
    try:
        return f"{kind} {abs(status)}, {signal.Signals(number).name}"
    except ValueError:
        return f"status {status}"


def split_diagnostics(stderr):
    """Split what subc wrote to stderr into its diagnostics: a list of (the line of the error or
    warning, all the lines of the diagnostic), and of (None, lines) for a line that is no part of
    one, such as one of a sanitizer's report, with the lines before it that only a diagnostic can
    follow."""
    lines = stderr.split("\n")
    if lines[-1] == "":
        lines.pop()

    def after_shown(i):
        """The index after the line i, its source line and the marker, if they are shown."""
        return i + (3 if i + 2 < len(lines) and MARKER_RE.fullmatch(lines[i + 2]) else 1)

    res = []
    start = 0
    while start < len(lines):
        i = start
        while i < len(lines) and INCLUDED_RE.fullmatch(lines[i]):
            i += 1
        head = lines[i] if i < len(lines) and HEAD_RE.fullmatch(lines[i]) else None
        if head is None:
            i += 1
        else:
            i = after_shown(i)
            while i < len(lines) and NOTE_RE.fullmatch(lines[i]):
                i = after_shown(i)
        res.append((head, lines[start:i]))
        start = i
    return res
