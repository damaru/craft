#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

static void die(const char *msg) {
    fprintf(stderr, "FAIL: %s (errno=%d)\n", msg, errno);
    exit(1);
}

static void test_wayland_ipc(void) {
    int srv = socket(AF_UNIX, SOCK_STREAM, 0);
    if (srv < 0) die("socket AF_UNIX");

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/tmp/wayland-0");

    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) != 0) die("bind /tmp/wayland-0");
    if (listen(srv, 4) != 0) die("listen /tmp/wayland-0");

    pid_t pid = fork();
    if (pid < 0) die("fork");

    if (pid == 0) {
        /* Child: Wayland client — creates wl_shm memfd, writes pixel, passes FD via SCM_RIGHTS */
        close(srv);
        int cli = socket(AF_UNIX, SOCK_STREAM, 0);
        if (cli < 0) die("child socket");
        if (connect(cli, (struct sockaddr *)&addr, sizeof(addr)) != 0) die("child connect");

        int mfd = (int)syscall(SYS_memfd_create, "wl_shm", 0);
        if (mfd < 0) die("memfd_create");
        if (ftruncate(mfd, 4096) != 0) die("ftruncate memfd");

        uint32_t *fb = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, mfd, 0);
        if (fb == MAP_FAILED) die("child mmap MAP_SHARED");
        fb[0] = 0xDEADBEEFu;
        fb[1] = 0x11223344u;

        char tag[4] = "WL0";
        struct iovec iov = { .iov_base = tag, .iov_len = 3 };
        union {
            char buf[CMSG_SPACE(sizeof(int))];
            struct cmsghdr align;
        } u;
        memset(&u, 0, sizeof(u));
        struct msghdr msg;
        memset(&msg, 0, sizeof(msg));
        msg.msg_iov = &iov;
        msg.msg_iovlen = 1;
        msg.msg_control = u.buf;
        msg.msg_controllen = sizeof(u.buf);
        struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
        cmsg->cmsg_level = SOL_SOCKET;
        cmsg->cmsg_type = SCM_RIGHTS;
        cmsg->cmsg_len = CMSG_LEN(sizeof(int));
        memcpy(CMSG_DATA(cmsg), &mfd, sizeof(int));

        if (sendmsg(cli, &msg, 0) != 3) die("child sendmsg SCM_RIGHTS");

        char ack[8] = {0};
        if (read(cli, ack, 3) != 3 || memcmp(ack, "ACK", 3) != 0) die("child read ACK");

        /* Verify compositor's write to shared framebuffer is visible! */
        if (fb[0] != 0xCAFEBABEu) {
            fprintf(stderr, "FAIL: shared fb[0]=0x%x expected 0xCAFEBABE\n", fb[0]);
            _exit(2);
        }
        munmap(fb, 4096);
        close(mfd);
        close(cli);
        _exit(0);
    }

    /* Parent: Wayland compositor — accepts client, receives memfd via SCM_RIGHTS, mmaps MAP_SHARED */
    int cfd = accept(srv, NULL, NULL);
    if (cfd < 0) die("accept /tmp/wayland-0");

    char tag[8] = {0};
    struct iovec iov = { .iov_base = tag, .iov_len = 3 };
    union {
        char buf[CMSG_SPACE(sizeof(int))];
        struct cmsghdr align;
    } u;
    memset(&u, 0, sizeof(u));
    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = u.buf;
    msg.msg_controllen = sizeof(u.buf);

    if (recvmsg(cfd, &msg, 0) != 3 || memcmp(tag, "WL0", 3) != 0) die("parent recvmsg");

    struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
    if (!cmsg || cmsg->cmsg_level != SOL_SOCKET || cmsg->cmsg_type != SCM_RIGHTS) {
        die("missing SCM_RIGHTS cmsg");
    }
    int recv_mfd = -1;
    memcpy(&recv_mfd, CMSG_DATA(cmsg), sizeof(int));
    if (recv_mfd < 0) die("invalid received memfd");

    uint32_t *fb = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, recv_mfd, 0);
    if (fb == MAP_FAILED) die("parent mmap MAP_SHARED");
    if (fb[0] != 0xDEADBEEFu || fb[1] != 0x11223344u) {
        fprintf(stderr, "FAIL: parent fb[0]=0x%x fb[1]=0x%x\n", fb[0], fb[1]);
        exit(1);
    }
    fb[0] = 0xCAFEBABEu;
    if (write(cfd, "ACK", 3) != 3) die("parent write ACK");

    int st = 0;
    waitpid(pid, &st, 0);
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) die("child exited non-zero");

    munmap(fb, 4096);
    close(recv_mfd);
    close(cfd);
    close(srv);
    printf("[m5] PASS 1: named AF_UNIX (/tmp/wayland-0) + SCM_RIGHTS + MAP_SHARED memfd\n");
}

static void test_epoll(void) {
    int ep = epoll_create1(EPOLL_CLOEXEC);
    if (ep < 0) die("epoll_create1");

    int pfd[2];
    if (pipe(pfd) != 0) die("pipe");
    int efd = eventfd(0, EFD_NONBLOCK);
    if (efd < 0) die("eventfd");

    struct epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.u64 = 0x1111;
    if (epoll_ctl(ep, EPOLL_CTL_ADD, pfd[0], &ev) != 0) die("epoll_ctl ADD pipe");

    ev.events = EPOLLIN;
    ev.data.u64 = 0x2222;
    if (epoll_ctl(ep, EPOLL_CTL_ADD, efd, &ev) != 0) die("epoll_ctl ADD eventfd");

    struct epoll_event out[4];
    int n = epoll_wait(ep, out, 4, 0);
    if (n != 0) die("epoll_wait idle should be 0");

    uint64_t one = 1;
    if (write(efd, &one, 8) != 8) die("write eventfd");
    n = epoll_wait(ep, out, 4, 10);
    if (n != 1 || out[0].data.u64 != 0x2222 || !(out[0].events & EPOLLIN)) {
        fprintf(stderr, "FAIL: epoll eventfd n=%d data=0x%lx ev=0x%x\n", n, (unsigned long)out[0].data.u64, out[0].events);
        exit(1);
    }
    uint64_t val = 0;
    read(efd, &val, 8);

    if (write(pfd[1], "X", 1) != 1) die("write pipe");
    n = epoll_wait(ep, out, 4, 10);
    if (n != 1 || out[0].data.u64 != 0x1111 || !(out[0].events & EPOLLIN)) {
        die("epoll pipe");
    }

    close(pfd[0]);
    close(pfd[1]);
    close(efd);
    close(ep);
    printf("[m5] PASS 2: real epoll_create1 + epoll_ctl + epoll_wait (eventfd + pipe)\n");
}

static void test_proc_and_fs(void) {
    char buf[512];
    int fd = open("/proc/cpuinfo", O_RDONLY);
    if (fd < 0) die("open /proc/cpuinfo");
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) die("read /proc/cpuinfo");
    buf[n] = 0;
    if (!strstr(buf, "GenuineCraft")) die("/proc/cpuinfo missing GenuineCraft");

    fd = open("/proc/self/status", O_RDONLY);
    if (fd < 0) die("open /proc/self/status");
    n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) die("read /proc/self/status");

    /* Test rename + flock + fsync + copy_file_range on writable /tmp */
    int f1 = open("/tmp/m5_a.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (f1 < 0) die("create /tmp/m5_a.txt");
    if (flock(f1, LOCK_EX) != 0) die("flock");
    if (write(f1, "hello-m5", 8) != 8) die("write m5_a");
    if (fsync(f1) != 0) die("fsync");
    close(f1);

    if (rename("/tmp/m5_a.txt", "/tmp/m5_b.txt") != 0) die("rename");

    int f2 = open("/tmp/m5_b.txt", O_RDONLY);
    if (f2 < 0) die("open renamed /tmp/m5_b.txt");
    int f3 = open("/tmp/m5_c.txt", O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (f3 < 0) die("create /tmp/m5_c.txt");
    ssize_t copied = syscall(SYS_copy_file_range, f2, NULL, f3, NULL, 8, 0);
    if (copied != 8) die("copy_file_range");
    lseek(f3, 0, SEEK_SET);
    memset(buf, 0, 16);
    if (read(f3, buf, 8) != 8 || memcmp(buf, "hello-m5", 8) != 0) die("verify copy_file_range");
    close(f2);
    close(f3);
    unlink("/tmp/m5_b.txt");
    unlink("/tmp/m5_c.txt");
    printf("[m5] PASS 3: /proc/{cpuinfo,self/status} + rename + flock + fsync + copy_file_range\n");
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("[m5] starting Milestone 5 Wayland-IPC + epoll + distro syscall suite...\n");
    test_wayland_ipc();
    test_epoll();
    test_proc_and_fs();
    printf("ALL_M5_SYSCALL_TESTS_PASSED\n");
    return 0;
}
