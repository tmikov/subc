/* As the SDK's: a guard, and __attribute__ as it is. */
#ifndef _CDEFS_H_
#define _CDEFS_H_
#if !defined(__GNUC__) || __GNUC__ < 4
#warning "Unsupported compiler detected"
#endif
#define __dead2 __attribute__((__noreturn__))
void sdk_cdefs(void) __dead2;
#endif
