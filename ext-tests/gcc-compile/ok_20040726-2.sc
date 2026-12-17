// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040726-2.c
// tags: portable c89
// c-note: const aggregate {0,0} spelled with the character array
// c-note: zero-filled. const A *const B = &C cannot be a SafeC const
// c-note: initializer (E601 on & in compile-time code), so B is a var
// c-note: global initialized from &C inside foo's unsafe block on
// c-note: first use. B->n element pointer formed inside unsafe.
struct A {
    n: [129]c_char
}
const C: A = A { n: [0, ..] };
var B: ptr const A = null;
extern "C" {
    fn bar(s: ptr const c_char) -> void;
}
fn foo() -> void {
    var p: ptr const c_char = null;
    unsafe {
        if (B == null) {
            B = (&C) as ptr const A;
        }
        p = (&((*B).n[0 as usize])) as ptr const c_char;
    }
    bar(p);
}
