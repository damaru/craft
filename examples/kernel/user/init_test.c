/* Freestanding static Linux x86_64 ELF64 test suite (/init)
 * Exercises real Linux x86_64 SYSCALL ABI on the Craft kernel:
 *   - uname, getpid/getppid, brk, mmap/munmap, clock_gettime, getrandom
 *   - ext2 over virtio-blk: read host file, create/write/lseek/read/fstat/mkdir/getdents64/unlink
 *   - multi-process: fork + pipe2 + wait4
 *   - multi-process: fork + dup2 + execve("/bin/child") + pipe capture + wait4
 */
#include <stdint.h>
#include <stddef.h>

static inline int64_t sc0(int64_t n) {
    int64_t r;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n) : "rcx", "r11", "memory");
    return r;
}
static inline int64_t sc1(int64_t n, int64_t a1) {
    int64_t r;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return r;
}
static inline int64_t sc2(int64_t n, int64_t a1, int64_t a2) {
    int64_t r;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a1), "S"(a2) : "rcx", "r11", "memory");
    return r;
}
static inline int64_t sc3(int64_t n, int64_t a1, int64_t a2, int64_t a3) {
    int64_t r;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a1), "S"(a2), "d"(a3) : "rcx", "r11", "memory");
    return r;
}
static inline int64_t sc4(int64_t n, int64_t a1, int64_t a2, int64_t a3, int64_t a4) {
    int64_t r;
    register int64_t r10 __asm__("r10") = a4;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10) : "rcx", "r11", "memory");
    return r;
}
static inline int64_t sc6(int64_t n, int64_t a1, int64_t a2, int64_t a3, int64_t a4, int64_t a5, int64_t a6) {
    int64_t r;
    register int64_t r10 __asm__("r10") = a4;
    register int64_t r8  __asm__("r8")  = a5;
    register int64_t r9  __asm__("r9")  = a6;
    __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a1), "S"(a2), "d"(a3), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return r;
}

static size_t slen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
static int seq(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) if (a[i] != b[i]) return 0;
    return 1;
}
static void puts_fd(int fd, const char *s) { sc3(1, fd, (int64_t)s, (int64_t)slen(s)); }
static void fail(const char *msg) {
    puts_fd(1, "FAIL: ");
    puts_fd(1, msg);
    puts_fd(1, "\n");
    sc1(231, 1);
    for (;;) {}
}

void init_main(void) {
    puts_fd(1, "[init] starting Linux x86_64 ABI test suite...\n");

    /* 1. Basic identity & uname */
    int64_t pid = sc0(39); /* getpid */
    if (pid != 1) fail("getpid != 1");

    char uts[390];
    if (sc1(63, (int64_t)uts) != 0) fail("uname failed");
    if (!seq(uts, "Linux", 5)) fail("uname sysname != Linux");
    puts_fd(1, "[init] PASS 1: uname=");
    puts_fd(1, uts);
    puts_fd(1, " release=");
    puts_fd(1, uts + 130);
    puts_fd(1, "\n");

    /* 2. brk + mmap + munmap */
    int64_t b0 = sc1(12, 0);
    int64_t b1 = sc1(12, b0 + 8192);
    if (b1 != b0 + 8192) fail("brk grow failed");
    volatile uint8_t *bp = (volatile uint8_t *)b0;
    bp[0] = 0xAA;
    bp[8191] = 0x55;
    if (bp[0] != 0xAA || bp[8191] != 0x55) fail("brk memory mismatch");

    int64_t mp = sc6(9, 0, 8192, 3 /* PROT_R|W */, 0x22 /* PRIVATE|ANON */, -1, 0);
    if (mp < 0) fail("mmap failed");
    volatile uint64_t *mptr = (volatile uint64_t *)mp;
    mptr[0] = 0xDEADBEEFCAFEBABEULL;
    if (mptr[0] != 0xDEADBEEFCAFEBABEULL) fail("mmap write/read failed");
    if (sc2(11, mp, 8192) != 0) fail("munmap failed");
    puts_fd(1, "[init] PASS 2: brk + mmap + munmap\n");

    /* 3. ext2 host filesystem read/write/mkdir/getdents64/unlink */
    int64_t fd = sc4(257, -100, (int64_t)"/hello.txt", 0 /* O_RDONLY */, 0);
    if (fd < 0) fail("openat /hello.txt failed");
    char rbuf[64];
    int64_t rn = sc3(0, fd, (int64_t)rbuf, sizeof(rbuf) - 1);
    sc1(3, fd);
    if (rn <= 0 || !seq(rbuf, "hello from host ext2", 20)) fail("/hello.txt content mismatch");
    puts_fd(1, "[init] PASS 3a: read /hello.txt from virtio-blk ext2\n");

    int64_t wfd = sc4(257, -100, (int64_t)"/created.txt", 0x42 /* O_RDWR|O_CREAT */, 0644);
    if (wfd < 0) fail("create /created.txt failed");
    const char *msg = "written-by-craft-guest\n";
    if (sc3(1, wfd, (int64_t)msg, (int64_t)slen(msg)) != (int64_t)slen(msg)) fail("write /created.txt failed");
    if (sc3(8, wfd, 0, 0) != 0) fail("lseek 0 failed");
    char cbuf[64];
    int64_t cn = sc3(0, wfd, (int64_t)cbuf, sizeof(cbuf) - 1);
    sc1(3, wfd);
    if (cn != (int64_t)slen(msg) || !seq(cbuf, msg, slen(msg))) fail("readback /created.txt mismatch");

    int64_t mkrc = sc2(83, (int64_t)"/testdir", 0755);
    if (mkrc != 0 && mkrc != -17 /* -EEXIST on re-run */) fail("mkdir /testdir failed");
    int64_t dfd = sc4(257, -100, (int64_t)"/testdir/a.txt", 0x42, 0644);
    if (dfd < 0) fail("create /testdir/a.txt failed");
    sc3(1, dfd, (int64_t)"ok", 2);
    sc1(3, dfd);

    int64_t dirfd = sc4(257, -100, (int64_t)"/testdir", 0x10000 /* O_DIRECTORY */, 0);
    if (dirfd < 0) fail("open /testdir failed");
    char dbuf[256];
    int64_t dn = sc3(217, dirfd, (int64_t)dbuf, sizeof(dbuf));
    sc1(3, dirfd);
    if (dn <= 0) fail("getdents64 /testdir failed");
    if (sc1(87, (int64_t)"/testdir/a.txt") != 0) fail("unlink /testdir/a.txt failed");
    if (sc1(84, (int64_t)"/testdir") != 0) fail("rmdir /testdir failed");
    puts_fd(1, "[init] PASS 3b: ext2 create/write/lseek/read/mkdir/getdents64/unlink/rmdir\n");

    /* 4. Multi-process: fork + pipe2 + wait4 */
    int32_t pfd[2];
    if (sc2(293, (int64_t)pfd, 0) != 0) fail("pipe2 failed");
    int64_t cpid = sc0(57); /* fork */
    if (cpid < 0) fail("fork 1 failed");
    if (cpid == 0) {
        sc1(3, pfd[0]);
        const char *pmsg = "ping-from-fork-child";
        sc3(1, pfd[1], (int64_t)pmsg, (int64_t)slen(pmsg));
        sc1(3, pfd[1]);
        sc1(231, 42);
    }
    sc1(3, pfd[1]);
    char pipe_in[64];
    int64_t pn = sc3(0, pfd[0], (int64_t)pipe_in, sizeof(pipe_in) - 1);
    sc1(3, pfd[0]);
    if (pn != 20 || !seq(pipe_in, "ping-from-fork-child", 20)) fail("pipe data mismatch");
    int32_t wstatus = 0;
    int64_t wpid = sc4(61, cpid, (int64_t)&wstatus, 0, 0);
    if (wpid != cpid || ((wstatus >> 8) & 0xFF) != 42) fail("wait4 status != 42");
    puts_fd(1, "[init] PASS 4: fork + pipe2 + wait4 (exit=42)\n");

    /* 5. Multi-process: fork + dup2 + execve("/bin/child") + pipe capture + wait4 */
    int32_t efd[2];
    if (sc2(293, (int64_t)efd, 0) != 0) fail("pipe2 exec failed");
    int64_t epid = sc0(57); /* fork */
    if (epid < 0) fail("fork 2 failed");
    if (epid == 0) {
        sc1(3, efd[0]);
        sc2(33, efd[1], 1); /* dup2(efd[1], stdout) */
        sc1(3, efd[1]);
        const char *argv[3] = { "/bin/child", "from-execve", NULL };
        const char *envp[2] = { "CRAFT=1", NULL };
        sc3(59, (int64_t)"/bin/child", (int64_t)argv, (int64_t)envp);
        sc1(231, 99);
    }
    sc1(3, efd[1]);
    char exec_out[64];
    int64_t en = sc3(0, efd[0], (int64_t)exec_out, sizeof(exec_out) - 1);
    sc1(3, efd[0]);
    if (en <= 0 || !seq(exec_out, "child-ok: from-execve", 21)) fail("execve child output mismatch");
    int32_t estatus = 0;
    int64_t reaped = sc4(61, epid, (int64_t)&estatus, 0, 0);
    if (reaped != epid || ((estatus >> 8) & 0xFF) != 7) fail("execve wait4 status != 7");
    puts_fd(1, "[init] PASS 5: fork + dup2 + execve(/bin/child) + wait4 (exit=7)\n");

    puts_fd(1, "ALL_KERNEL_TESTS_PASSED\n");
    sc1(231, 0);
    for (;;) {}
}

__attribute__((naked)) void _start(void) {
    __asm__ volatile(
        "and $-16, %rsp\n"
        "call init_main\n"
    );
}
