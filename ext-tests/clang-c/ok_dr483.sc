// source: refs/rust/src/llvm-project/clang/test/C/drs/dr483.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream is expected-no-diagnostics: `#line 500`, `#define
// MAC() __LINE__`, `#line 1000`, _Static_assert(MAC()==1000) proves
// __LINE__ in a macro body is the expansion line. SafeC macros/#line/
// __LINE__ do not exist, so MAC becomes a plain fn returning the
// expansion-line constant 1000 (function-like macro -> plain fn per
// TRANSLATION.md) and the assert becomes an equality check; the 500
// definition-line is recorded in this note only. main added (C none).
fn mac() -> i32 { return 1000; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (mac() != 1000) { bad += 1; }
    return bad;
}
