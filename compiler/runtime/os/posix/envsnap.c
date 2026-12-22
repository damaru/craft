#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "craft_trap.h"

#include "internal.h"

extern char **environ;

static struct sc_env_entry *sc_env_entries;
static size_t sc_env_count;
static int sc_env_ready;

void sc_env_snapshot_init(void)
{
    char **e;
    size_t count = 0;
    size_t total = 0;
    size_t i;
    size_t off;
    struct sc_env_entry *arr;
    uint8_t *buf;

    if (sc_env_ready)
        return;
    if (environ != NULL) {
        for (e = environ; *e != NULL; e++) {
            const char *s = *e;
            size_t len;

            if (strchr(s, '=') == NULL)
                continue;
            len = strlen(s) + 1;
            if (total > SIZE_MAX - len || count == SIZE_MAX)
                sc_trap_startup("os", "out of memory");
            total += len;
            count++;
        }
    }
    arr = NULL;
    buf = NULL;
    if (count > 0) {
        if (count > SIZE_MAX / sizeof(*arr))
            sc_trap_startup("os", "out of memory");
        arr = (struct sc_env_entry *)malloc(count * sizeof(*arr));
        if (arr == NULL)
            sc_trap_startup("os", "out of memory");
        buf = (uint8_t *)malloc(total);
        if (buf == NULL) {
            free(arr);
            sc_trap_startup("os", "out of memory");
        }
    }
    i = 0;
    off = 0;
    if (environ != NULL) {
        for (e = environ; *e != NULL; e++) {
            const char *s = *e;
            const char *eq = strchr(s, '=');
            size_t len;
            size_t nlen;

            if (eq == NULL)
                continue;
            len = strlen(s) + 1;
            nlen = (size_t)(eq - s);
            memcpy(buf + off, s, len);
            arr[i].name = buf + off;
            arr[i].name_len = nlen;
            arr[i].value = buf + off + nlen + 1;
            arr[i].value_len = len - nlen - 2;
            i++;
            off += len;
        }
    }
    sc_env_entries = arr;
    sc_env_count = count;
    sc_env_ready = 1;
}

const struct sc_env_entry *sc_env_snapshot(size_t *count)
{
    if (!sc_env_ready)
        sc_env_snapshot_init();
    if (count != NULL)
        *count = sc_env_count;
    return sc_env_entries;
}
