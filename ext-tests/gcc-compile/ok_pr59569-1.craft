// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59569-1.c
// tags: portable c89
// c-note: the extern char c declaration is given storage as a
// c-note: var global (extern data declarations are not
// c-note: accepted). i is a var parameter because the body
// c-note: decrements it; the --i used as the index is sequenced
// c-note: (decrement, then store). The dereference store and the
// c-note: &c are inside unsafe.
var c: c_char = 0;
fn foo(var i: i32, j: ptr ptr c_char) -> void {
    while (i != 0) {
        i -= 1;
        unsafe {
            j[i as usize] = (&c) as ptr c_char;
        }
    }
}
