#include "harness.h"
#include "sema/tcfg.h"

#include <string.h>

int main(void) {
    TargetCfg t;
    char buf[4096];

    tcfg_host(&t);
    CHECK(t.ptr_bits == 32 || t.ptr_bits == 64);
    CHECK(t.usize_bits == t.ptr_bits);
    CHECK(t.hosted);
    CHECK(!t.debug);
    CHECK_EQ_INT((int)t.prim[0].size, 1);
    CHECK_EQ_INT((int)t.prim[3].size, 8);

    CHECK_EQ_INT(tcfg_set(&t, "ptr-bits", "32"), 0);
    CHECK_EQ_INT((int)t.ptr_bits, 32);
    CHECK_EQ_INT((int)t.prim[4].size, 4);            /* ptr follows the width */
    CHECK_EQ_INT((int)t.prim[15].size, 4);           /* c_long too */
    CHECK_EQ_INT(tcfg_set(&t, "ptr-bits", "64"), 0);
    CHECK_EQ_INT((int)t.prim[4].size, 8);
    CHECK_EQ_INT((int)t.prim[15].size, 8);
    CHECK_EQ_INT(tcfg_set(&t, "ptr-bits", "32"), 0);    /* back for the text check */
    CHECK_EQ_INT(tcfg_set(&t, "ptr-bits", "17"), -1);
    CHECK_EQ_INT(tcfg_set(&t, "arch", "aarch64"), 0);
    CHECK_EQ_INT(t.arch, 3);                         /* ARCH_AARCH64 */
    CHECK_EQ_INT(tcfg_set(&t, "arch", "arm32"), 0);
    CHECK_EQ_INT(t.arch, 2);                         /* ARCH_ARM32 */
    CHECK_EQ_INT(tcfg_set(&t, "arch", "aarch64"), 0);
    CHECK_EQ_INT(tcfg_set(&t, "os", "windows"), 0);
    CHECK_EQ_INT(t.os, 3);                           /* OS_WINDOWS */
    CHECK_EQ_INT(tcfg_set(&t, "os", "freestanding"), 0);
    CHECK_EQ_INT(t.os, 0);
    CHECK_EQ_INT(tcfg_set(&t, "endian", "big"), 0);
    CHECK_EQ_INT(t.endian, 1);                       /* END_BIG */
    CHECK_EQ_INT(tcfg_set(&t, "endian", "little"), 0);
    CHECK_EQ_INT(t.endian, 0);
    CHECK_EQ_INT(tcfg_set(&t, "debug", "true"), 0);
    CHECK(t.debug);
    CHECK_EQ_INT(tcfg_set(&t, "no-such-key", "1"), -1);

    tcfg_text(&t, buf, sizeof buf);
    CHECK(strstr(buf, "arch=3\n") != NULL);
    CHECK(strstr(buf, "ptr-bits=32\n") != NULL);
    CHECK(strstr(buf, "debug=1\n") != NULL);
    CHECK(strstr(buf, "poll-interval-ms=") != NULL);

    {
        char buf2[4096];

        tcfg_text(&t, buf2, sizeof buf2);
        CHECK_EQ_STR(buf2, buf);
    }

    TEST_MAIN_END()
}
