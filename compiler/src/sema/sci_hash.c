/* Hashes recorded by the interface subsystem.
 *
 * `sci_source_hash` and `sci_iface_hash` exist separately because they answer
 * different questions, though both digest bytes: a source is opened only to
 * be hashed, and an interface is hashed exactly as stored.  Consumers declare
 * these two prototypes themselves (interface.h is frozen for M2c):
 *
 *   void sci_source_hash(const void *p, size_t n, char out[65]);
 *   void sci_iface_hash(const void *p, size_t n, char out[65]);
 *
 * `iface_config_hash` is the one configuration hash.  Its input is
 * `tcfg_text` followed by every extra value, with the extras ordered by key.
 * Each value is already rendered canonical `key=value` text (M6's
 * target_cc_canon / cc_canon_extra), so it is appended verbatim; a value
 * without a trailing newline gets one so records stay separated. */

#include "interface.h"

#include <stdlib.h>
#include <string.h>

#include "base/hash.h"

#define TCFG_TEXT_MAX 8192

static void sha_buf(const void *p, size_t n, char out[65]) {
    Sha256 c;
    uint8_t d[32];

    sha256_init(&c);
    sha256_update(&c, p ? p : "", n);
    sha256_final(&c, d);
    sha256_hex(d, out);
}

void sci_source_hash(const void *p, size_t n, char out[65]) {
    sha_buf(p, n, out);
}

void sci_iface_hash(const void *p, size_t n, char out[65]) {
    sha_buf(p, n, out);
}

typedef struct ExtraItem {
    const CfgKV *kv;
    uint32_t seq;
} ExtraItem;

static int cmp_extra(const void *a, const void *b) {
    const ExtraItem *x = a, *y = b;
    const char *kx = x->kv->k ? x->kv->k : "";
    const char *ky = y->kv->k ? y->kv->k : "";
    int c = strcmp(kx, ky);

    if (c)
        return c;
    return (x->seq > y->seq) - (x->seq < y->seq);
}

void iface_config_hash(const TargetCfg *t, const CfgKV *extra, uint32_t n, char out[65]) {
    char cfg[TCFG_TEXT_MAX];
    Sha256 c;
    uint8_t d[32];
    ExtraItem *items = NULL;

    sha256_init(&c);
    tcfg_text(t, cfg, sizeof cfg);
    cfg[sizeof cfg - 1] = '\0';
    sha256_update(&c, cfg, strlen(cfg));

    if (n) {
        items = xmalloc((size_t)n * sizeof *items);
        for (uint32_t i = 0; i < n; i++) {
            items[i].kv = &extra[i];
            items[i].seq = i;
        }
        qsort(items, n, sizeof *items, cmp_extra);
        for (uint32_t i = 0; i < n; i++) {
            const char *v = items[i].kv->v ? items[i].kv->v : "";
            size_t len = strlen(v);

            if (len) {
                sha256_update(&c, v, len);
                if (v[len - 1] != '\n')
                    sha256_update(&c, "\n", 1);
            }
        }
        free(items);
    }

    sha256_final(&c, d);
    sha256_hex(d, out);
}

/* Per-item content hash (spec/proposals/per-item-sci-hashes.md). */
void sci_item_hash(const char *kind, const char *name, const char *sig, char out[65]) {
    Sha256 c;
    uint8_t d[32];

    sha256_init(&c);
    if (kind) sha256_update(&c, kind, strlen(kind));
    sha256_update(&c, ":", 1);
    if (name) sha256_update(&c, name, strlen(name));
    sha256_update(&c, ":", 1);
    if (sig) sha256_update(&c, sig, strlen(sig));
    sha256_final(&c, d);
    sha256_hex(d, out);
}
