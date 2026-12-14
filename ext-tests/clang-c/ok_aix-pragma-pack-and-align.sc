// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/aix-pragma-pack-and-align.c
// tags: sema
// review: fixed E401 migration: 13 read-only globals `test1_a`, `test1_b`, `test2_a`, ... (+10 more) became const
// c-note: upstream is C++ with #pragma pack/align and checks XCOFF record
// layouts; several pragmas carry expected errors/warnings. SafeC has no
// namespaces, pragmas or sizeof, so each namespace is flattened with a
// testN_ prefix, the pragmas are dropped, the layout static data (sizeof) is
// dropped, and one globals pair per namespace is kept. main is added for the
// run-mode area.
struct test1_A { i: i32, d: f64 }
struct test1_B { i: i32, d: f64 }
const test1_a: i32 = 0;
const test1_b: i32 = 0;

struct test2_A { i: i32, d: f64 }
struct test2_B { i: i32, d: f64 }
const test2_a: i32 = 0;
const test2_b: i32 = 0;

struct test3_A { d: f64 }
const test3_a: i32 = 0;

struct test4_A { i: i32, d: f64 }
const test4_a: i32 = 0;
const test4_i: i32 = 0;

struct test5_A { i: i32, d: f64 }
const test5_a: i32 = 0;

struct test6_A { i: i32, d: f64 }
const test6_a: i32 = 0;
const test6_i: i32 = 0;

struct test8_A { i: i32, d: f64 }
const test8_a: i32 = 0;

struct test9_A { i: i32, d: f64 }
const test9_a: i32 = 0;

struct test10_A { i: i32, d: f64 }
const test10_a: i32 = 0;

fn main() -> i32 {
    return test1_a + test1_b + test2_a + test2_b + test3_a + test4_a + test4_i
        + test5_a + test6_a + test6_i + test8_a + test9_a + test10_a;
}
