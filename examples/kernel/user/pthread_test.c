/* Real glibc pthreads + futex + eventfd2 + memfd_create + /proc/self/exe test! */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/eventfd.h>
#include <sys/mman.h>
#include <sys/syscall.h>

static pthread_mutex_t g_mtx = PTHREAD_MUTEX_INITIALIZER;
static int g_counter = 0;

static void *worker(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < 100; i++) {
        pthread_mutex_lock(&g_mtx);
        g_counter += id;
        pthread_mutex_unlock(&g_mtx);
        sched_yield();
    }
    return (void *)(intptr_t)(id * 10);
}

int main(void) {
    printf("[threads] starting glibc pthread + futex + eventfd + memfd test...\n");
    fflush(stdout);

    /* 1. /proc/self/exe */
    char exe[256] = {0};
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (n <= 0 || strcmp(exe, "/usr/bin/pthread_test") != 0) {
        printf("FAIL: readlink /proc/self/exe got '%s' (n=%zd)\n", exe, n);
        return 1;
    }
    printf("[threads] PASS 1: /proc/self/exe = %s\n", exe);

    /* 2. memfd_create + write + lseek + read */
    int mfd = memfd_create("craft_mem", 0);
    if (mfd < 0) { printf("FAIL: memfd_create\n"); return 1; }
    const char *msg = "memfd-works-in-craft-kernel";
    if (write(mfd, msg, strlen(msg)) != (ssize_t)strlen(msg)) { printf("FAIL: memfd write\n"); return 1; }
    lseek(mfd, 0, SEEK_SET);
    char mbuf[64] = {0};
    if (read(mfd, mbuf, sizeof(mbuf) - 1) != (ssize_t)strlen(msg) || strcmp(mbuf, msg) != 0) {
        printf("FAIL: memfd readback '%s'\n", mbuf);
        return 1;
    }
    close(mfd);
    printf("[threads] PASS 2: memfd_create read/write\n");

    /* 3. eventfd2 */
    int efd = eventfd(5, 0);
    if (efd < 0) { printf("FAIL: eventfd\n"); return 1; }
    uint64_t add = 7, got = 0;
    if (write(efd, &add, 8) != 8 || read(efd, &got, 8) != 8 || got != 12) {
        printf("FAIL: eventfd got=%llu\n", (unsigned long long)got);
        return 1;
    }
    close(efd);
    printf("[threads] PASS 3: eventfd2 counter=%llu\n", (unsigned long long)got);

    /* 4. Real glibc pthreads + mutex + futex + pthread_join */
    pthread_t t1, t2;
    int id1 = 1, id2 = 2;
    if (pthread_create(&t1, NULL, worker, &id1) != 0) { printf("FAIL: pthread_create 1\n"); return 1; }
    if (pthread_create(&t2, NULL, worker, &id2) != 0) { printf("FAIL: pthread_create 2\n"); return 1; }
    void *r1 = NULL, *r2 = NULL;
    pthread_join(t1, &r1);
    pthread_join(t2, &r2);
    if (g_counter != 300 || (intptr_t)r1 != 10 || (intptr_t)r2 != 20) {
        printf("FAIL: pthread counter=%d r1=%ld r2=%ld\n", g_counter, (long)r1, (long)r2);
        return 1;
    }
    printf("[threads] PASS 4: glibc pthreads + mutex + futex + join (counter=%d)\n", g_counter);
    printf("ALL_THREAD_TESTS_PASSED\n");
    return 0;
}
