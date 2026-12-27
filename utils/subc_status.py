"""
subc_status.py - how a run of subc ended: whether it is an end that subc has, or a crash or the
report of a sanitizer, which must not pass for the error that a test expects.

Shared by the scripts that run subc; not a program. It needs Python 3.8 or later.
"""

import signal

# The statuses with which subc ends: 0, and 1 after any error (see main() in src/subc.c).
SUBC_STATUSES = (0, 1)
# The status with which a build with sanitizers ends after a report, once the environment has been
# through set_sanitizer_status(). By default it is 1, that of an ordinary error.
SANITIZER_STATUS = 86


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
