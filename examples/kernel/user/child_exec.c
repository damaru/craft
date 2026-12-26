/* Helper static Linux x86_64 ELF64 binary (/bin/child) invoked by init via execve(). */
#include <stdint.h>
#include <stddef.h>

static inline int64_t sc1(int64_t n, int64_t a1) {
    int64_t r;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return r;
}
static inline int64_t sc3(int64_t n, int64_t a1, int64_t a2, int64_t a3) {
    int64_t r;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return r;
}
static size_t slen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }

void c_entry(uint64_t *sp) {
    uint64_t argc = sp[0];
    const char **argv = (const char **)(sp + 1);
    const char *pfx = "child-ok: ";
    sc3(1, 1, (int64_t)pfx, (int64_t)slen(pfx));
    if (argc >= 2 && argv[1]) {
        sc3(1, 1, (int64_t)argv[1], (int64_t)slen(argv[1]));
    }
    sc3(1, 1, (int64_t)"\n", 1);
    sc1(231, 7);
    for (;;) {}
}

__attribute__((naked)) void _start(void) {
    __asm__ volatile(
        "mov %rsp, %rdi\n"
        "and $-16, %rsp\n"
        "call c_entry\n"
    );
}
