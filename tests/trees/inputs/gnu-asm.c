// `asm`: of the file scope, statements with operands, and objects in registers of x86-64. subc
// does not support them yet: no list has this file.

int c;
int *p;
struct S {
  int a;
} s;
void assembly(int in, char *mem) {
  __asm__("nop");
  __asm__ volatile("nop");
  __asm__("" : :);
  __asm__("" : "=r"(c));
  __asm__("%0 %1" : "=r"(c) : "r"(in));
  __asm__("" : "=r"(c), "=m"(*p) : "0"(1), "m"(*mem), "i"(3) : "memory", "cc");
  __asm__("%[out]" : [out] "=r"(c) : [in] "r"(in + 1));
  __asm__ goto("" : : : : out);
  __asm__ inline("nop");
  __asm__("" : : "r"(s.a));
  __asm__("" ::: "memory");
out:;
}
__asm__(".globl foo_from_asm");
register unsigned long sp_reg __asm__("rsp");
void registers(void) {
  register int r __asm__("eax") = 1;
  r;
}
