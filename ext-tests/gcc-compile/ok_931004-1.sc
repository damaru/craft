// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931004-1.c
// tags: portable c89 needs-cpp
// c-note: the macros are expanded by hand: D is 32 copies of A and
// c-note: subs holds 15 D values (480 entries), filled by a loop
// c-note: (string literals do not coerce to ptr const c_char). The dg
// c-note: stack-size line is dropped.
const a_str: str = "This is a long test that tests the structure initialization";
fn main() -> i32 {
    var subs: [480]ptr const c_char = [null, ..];
    for (var idx: i32 = 0; idx < 480; idx += 1) {
        unsafe {
            subs[idx as usize] = raw_ptr(a_str) as ptr const c_char;
        }
    }
    return 0;
}
