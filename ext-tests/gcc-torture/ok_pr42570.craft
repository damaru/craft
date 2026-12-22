// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42570.c
// tags: portable c99 needs-libc gcc-ext
// c-note: uint8_t foo[1][0] is the GNU zero-length array type; it
// c-note: becomes [1][0]c_uchar and sizeof of that type is kept and
// c-note: compared to 0 as usize (sizeof a type type-checks; no
// c-note: xfail since check passes).
extern "C" {
    fn abort() -> void;
}
type uint8_t = c_uchar;
var foo_g: [1][0]uint8_t = [[], ..];
fn main() -> i32 {
    if (sizeof([1][0]uint8_t) != (0 as usize)) {
        abort();
    }
    return 0;
}
