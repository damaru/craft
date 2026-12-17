// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43614.c
// tags: portable c89
// c-note: volatile on g_2 and the char pointers is dropped (no SafeC
// c-note: volatile); the goto LL655 self-loop is rewritten as
// c-note: while (true). Pointer formation, arithmetic and the int*
// c-note: dereference are sequenced inside one unsafe block.
extern "C" {
    fn foo(x: c_uint) -> void;
}
var g_2: [7]i32 = [0, ..];
fn main() -> i32 {
    var i_459: i32 = 0;
    var t2818: i32 = 0;
    var t2819: i32 = 0;
    var t2820: ptr c_char = null;
    var t2821: i32 = 0;
    var t2822: ptr c_char = null;
    var t2823: ptr i32 = null;
    var t2824: c_uint = 0;
    while (true) {
        unsafe {
            t2822 = (&g_2[0 as usize]) as ptr c_char;
            t2821 = i_459;
            t2820 = t2822 + (t2821 as usize);
            t2823 = t2820 as ptr i32;
            t2824 = *t2823 as c_uint;
        }
        foo(t2824);
        t2818 = i_459;
        t2819 = t2818 + 1;
        i_459 = t2819;
    }
}
