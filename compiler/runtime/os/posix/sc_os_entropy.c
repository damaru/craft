#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#if defined(__linux__)
#include <sys/random.h>
#endif
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || \
    defined(__NetBSD__) || defined(__DragonFly__)
#include <stdlib.h>
#endif

#include "safec_os.h"

#include "internal.h"

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

int sc_os_entropy(uint8_t *buf, size_t n)
{
    size_t done = 0;
    int saved = errno;
    int fd;
    int e;

    if (buf == NULL && n > 0) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (n == 0) {
        errno = saved;
        return SC_OK;
    }
#if defined(__linux__)
    while (done < n) {
        ssize_t r = getrandom(buf + done, n - done, 0);

        if (r < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (r == 0)
            break;
        done += (size_t)r;
    }
    if (done == n) {
        errno = saved;
        return SC_OK;
    }
#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || \
    defined(__NetBSD__) || defined(__DragonFly__)
    arc4random_buf(buf, n);
    errno = saved;
    return SC_OK;
#endif
    fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        e = errno;
        errno = e;
        return sc_errmap(e);
    }
    while (done < n) {
        ssize_t r = read(fd, buf + done, n - done);

        if (r < 0) {
            if (errno == EINTR)
                continue;
            e = errno;
            (void)close(fd);
            errno = e;
            return sc_errmap(e);
        }
        if (r == 0) {
            (void)close(fd);
            errno = EIO;
            return -SC_E_OTHER;
        }
        done += (size_t)r;
    }
    (void)close(fd);
    errno = saved;
    return SC_OK;
}
