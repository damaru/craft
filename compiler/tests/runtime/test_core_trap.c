/* Runtime tests for the libcraft trap routines: exact trap lines with the
   trailing newline, operand formatting, escaping and truncation
   (spec/language.md §14.4, Q160, Q193; spec/bindings.md §1.1, §6). */
#include "rt.h"

#include "craft_trap.h"

#define EXPECT_TRAP(expected, call) do { \
    RT_TRAP_RESET(); \
    if (setjmp(rt_trap_jmp) == 0) { \
        call; \
        fprintf(stderr, "%s:%d: expected trap did not happen: %s\n", \
                __FILE__, __LINE__, #call); \
        rt_fails++; \
    } else { \
        CHECK_EQ_INT(rt_trap_caught, 1); \
        CHECK_EQ_U64(rt_trap_len, strlen(expected)); \
        CHECK_EQ_MEM(rt_trap_msg, expected, strlen(expected)); \
        CHECK(rt_trap_msg[rt_trap_len] == '\0'); \
    } \
} while (0)

static void test_kinds(void)
{
    EXPECT_TRAP("k.craft:2:3: trap: division by zero\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_DIV_ZERO));
    EXPECT_TRAP("k.craft:2:3: trap: division overflow (MIN / -1)\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_DIV_OVERFLOW));
    EXPECT_TRAP("k.craft:2:3: trap: remainder by zero\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_REM_ZERO));
    EXPECT_TRAP("k.craft:2:3: trap: remainder overflow (MIN % -1)\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_REM_OVERFLOW));
    EXPECT_TRAP("k.craft:2:3: trap: shift count out of range\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_SHIFT));
    EXPECT_TRAP("k.craft:2:3: trap: float to integer conversion out of range or NaN\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_FLOAT_CONV));
    EXPECT_TRAP("k.craft:2:3: trap: integer conversion out of range\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_INT_CONV));
    EXPECT_TRAP("k.craft:2:3: trap: requires failed\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_REQUIRES));
    EXPECT_TRAP("k.craft:2:3: trap: key not found\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_KEY_ABSENT));
    EXPECT_TRAP("k.craft:2:3: trap: trap in drop\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_DROP));
    EXPECT_TRAP("k.craft:2:3: trap: allocation failed\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_ALLOC));
    EXPECT_TRAP("k.craft:2:3: trap: unreachable\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_UNREACHABLE));
    EXPECT_TRAP("k.craft:2:3: trap: unreachable\n",
                sc_trap_unreachable("k.craft", 2, 3));
    EXPECT_TRAP("k.craft:2:3: trap: integer overflow\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_OVERFLOW));
    EXPECT_TRAP("k.craft:2:3: trap: index out of range\n",
                sc_trap("k.craft", 2, 3, SC_TRAP_BOUNDS));
    EXPECT_TRAP("k.craft:2:3: trap: trap\n",
                sc_trap("k.craft", 2, 3, 0));
    EXPECT_TRAP("k.craft:2:3: trap: trap\n",
                sc_trap("k.craft", 2, 3, 99));
    EXPECT_TRAP("<unknown>:2:3: trap: unreachable\n",
                sc_trap(NULL, 2, 3, SC_TRAP_UNREACHABLE));
}

static void test_bounds(void)
{
    EXPECT_TRAP("cat.craft:41:20: trap: index 7 out of range for length 4\n",
                sc_trap_bounds("cat.craft", 41, 20, sc_val_u(7), 4));
    EXPECT_TRAP("a.craft:1:2: trap: index 0 out of range for length 0\n",
                sc_trap_bounds("a.craft", 1, 2, sc_val_u(0), 0));
    EXPECT_TRAP("a.craft:1:2: trap: index -3 out of range for length 10\n",
                sc_trap_bounds("a.craft", 1, 2, sc_val_s(-3), 10));
    EXPECT_TRAP("a.craft:1:2: trap: index -9223372036854775808 out of range for length 1\n",
                sc_trap_bounds("a.craft", 1, 2, sc_val_s(INT64_MIN), 1));
    EXPECT_TRAP("a.craft:1:2: trap: index 9223372036854775807 out of range for length 1\n",
                sc_trap_bounds("a.craft", 1, 2, sc_val_s(INT64_MAX), 1));
    EXPECT_TRAP("a.craft:1:2: trap: index 18446744073709551615 out of range for length 0\n",
                sc_trap_bounds("a.craft", 1, 2, sc_val_u(UINT64_MAX), 0));
}

static void test_explicit(void)
{
    static const uint8_t msg_ctrl[] = {
        0x61, 0x00, 0x0a, 0x7f, 0x62
    };
    static const uint8_t msg_all[] = {
        0x00, 0x01, 0x09, 0x0a, 0x0d, 0x1f, 0x20, 0x7e, 0x7f, 0x80, 0xff
    };
    static const char exp_ctrl[] =
        "t.craft:3:4: trap: explicit: a\\x00\\x0a\\x7fb\n";
    static const char exp_all[] =
        "t.craft:5:6: trap: explicit: \\x00\\x01\\x09\\x0a\\x0d\\x1f ~\\x7f"
        "\x80\xff\n";

    EXPECT_TRAP("t.craft:1:2: trap: explicit: hello\n",
                sc_trap_explicit("t.craft", 1, 2,
                                 (const uint8_t *)"hello", 5));
    EXPECT_TRAP(exp_ctrl,
                sc_trap_explicit("t.craft", 3, 4, msg_ctrl, sizeof msg_ctrl));
    EXPECT_TRAP(exp_all,
                sc_trap_explicit("t.craft", 5, 6, msg_all, sizeof msg_all));
    EXPECT_TRAP("t.craft:1:2: trap: explicit: \n",
                sc_trap_explicit("t.craft", 1, 2, NULL, 0));
    EXPECT_TRAP("t.craft:1:2: trap: explicit: \n",
                sc_trap_explicit("t.craft", 1, 2, msg_ctrl, 0));
    EXPECT_TRAP("t.craft:1:2: trap: explicit: a\n",
                sc_trap_explicit("t.craft", 1, 2, msg_ctrl, 1));
}

static size_t build_long_exp(char *out, const char *prefix, size_t msglen)
{
    size_t pn = strlen(prefix), i, o = 0;
    size_t clipped = msglen < 1024u ? msglen : 1024u;

    for (i = 0; i < pn; i++)
        out[o++] = prefix[i];
    for (i = 0; i < clipped; i++)
        out[o++] = 'A';
    if (msglen > 1024u) {
        out[o++] = '.';
        out[o++] = '.';
        out[o++] = '.';
    }
    out[o++] = '\n';
    out[o] = '\0';
    return o;
}

static void test_truncation(void)
{
    static uint8_t msg[2000];
    static char exp[4096];
    size_t i;

    for (i = 0; i < sizeof msg; i++)
        msg[i] = (uint8_t)'A';

    build_long_exp(exp, "big.craft:12:34: trap: explicit: ", 1024);
    EXPECT_TRAP(exp,
                sc_trap_explicit("big.craft", 12, 34, msg, 1024));

    build_long_exp(exp, "big.craft:12:34: trap: explicit: ", 1025);
    EXPECT_TRAP(exp,
                sc_trap_explicit("big.craft", 12, 34, msg, 1025));

    build_long_exp(exp, "big.craft:12:34: trap: explicit: ", 2000);
    EXPECT_TRAP(exp,
                sc_trap_explicit("big.craft", 12, 34, msg, 2000));
}

static void test_op(void)
{
    EXPECT_TRAP("op.craft:10:11: trap: integer overflow: -5, 9\n",
                sc_trap_op("op.craft", 10, 11, SC_TRAP_OVERFLOW, NULL, 2,
                           sc_val_s(-5), sc_val_u(9)));
    EXPECT_TRAP("op.craft:10:11: trap: capacity: -9223372036854775808, 18446744073709551615\n",
                sc_trap_op("op.craft", 10, 11, SC_TRAP_OVERFLOW, "capacity", 2,
                           sc_val_s(INT64_MIN), sc_val_u(UINT64_MAX)));
    EXPECT_TRAP("op.craft:10:11: trap: integer overflow: 7\n",
                sc_trap_op("op.craft", 10, 11, SC_TRAP_OVERFLOW, NULL, 1,
                           sc_val_s(7), sc_val_u(0)));
    EXPECT_TRAP("op.craft:10:11: trap: integer overflow\n",
                sc_trap_op("op.craft", 10, 11, SC_TRAP_OVERFLOW, NULL, 0,
                           sc_val_u(0), sc_val_u(0)));
    EXPECT_TRAP("op.craft:10:11: trap: integer overflow: 1, 2\n",
                sc_trap_op("op.craft", 10, 11, SC_TRAP_OVERFLOW, "", 2,
                           sc_val_s(1), sc_val_s(2)));
    EXPECT_TRAP("op.craft:10:11: trap: division by zero: 1, 0\n",
                sc_trap_op("op.craft", 10, 11, SC_TRAP_DIV_ZERO, NULL, 2,
                           sc_val_u(1), sc_val_u(0)));
    EXPECT_TRAP("op.craft:10:11: trap: trap: 4, 5\n",
                sc_trap_op("op.craft", 10, 11, 99, NULL, 2,
                           sc_val_u(4), sc_val_u(5)));
    EXPECT_TRAP("op.craft:10:11: trap: custom\n",
                sc_trap_op("op.craft", 10, 11, SC_TRAP_OVERFLOW, "custom", 0,
                           sc_val_u(0), sc_val_u(0)));
}

static void test_startup_stub_deadlock(void)
{
    EXPECT_TRAP("startup: posix binding init failed: init failed\n",
                sc_trap_startup("posix", "init failed"));
    EXPECT_TRAP("startup:  binding init failed: \n",
                sc_trap_startup(NULL, NULL));
    EXPECT_TRAP("sc_fs_open: trap: binding not selected: fs\n",
                sc_trap_stub("fs", "sc_fs_open"));
    EXPECT_TRAP(": trap: binding not selected: \n",
                sc_trap_stub(NULL, NULL));
    EXPECT_TRAP("deadlock: sc_mutex_lock would block forever (single thread binding)\n",
                sc_trap_deadlock("sc_mutex_lock"));
    EXPECT_TRAP("deadlock:  would block forever (single thread binding)\n",
                sc_trap_deadlock(NULL));
    EXPECT_TRAP("startup: os\\x0a binding init failed: bad\\x7f\n",
                sc_trap_startup("os\n", "bad\x7f"));
    EXPECT_TRAP("f\\x0a: trap: binding not selected: fa\\x09m\n",
                sc_trap_stub("fa\tm", "f\n"));
    EXPECT_TRAP("deadlock: x\\x0dy would block forever (single thread binding)\n",
                sc_trap_deadlock("x\ry"));
    {
        static char reason[2000];
        static char exp[2048];
        const char *prefix = "startup: os binding init failed: ";
        size_t pn = strlen(prefix), i, o = 0;

        for (i = 0; i < sizeof reason - 1u; i++)
            reason[i] = 'A';
        reason[sizeof reason - 1u] = '\0';
        for (i = 0; i < pn; i++)
            exp[o++] = prefix[i];
        for (i = 0; i < 1024u; i++)
            exp[o++] = 'A';
        exp[o++] = '.';
        exp[o++] = '.';
        exp[o++] = '.';
        exp[o++] = '\n';
        exp[o] = '\0';
        EXPECT_TRAP(exp, sc_trap_startup("os", reason));
    }
}

int main(void)
{
    test_kinds();
    test_bounds();
    test_explicit();
    test_truncation();
    test_op();
    test_startup_stub_deadlock();
    TEST_MAIN_END();
}
