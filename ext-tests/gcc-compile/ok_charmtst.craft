// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/charmtst.c
// tags: portable c89
// c-note: the bodiless foo/bar prototypes become extern "C"
// c-note: declarations with i32 parameters (char promotes to int at
// c-note: the call). char becomes c_char; the char parameter b is a
// c-note: var because the body assigns it. a++ is sequenced as a
// c-note: separate statement.
extern "C" {
    fn foo(a: i32) -> void;
    fn bar(a: i32, b: i32) -> void;
}
fn c_move_tst(var b: c_char) -> i32 {
    var a: c_char = 0;
    a = b;
    b = 'b' as c_char;
    foo(a as i32);
    foo(b as i32);
    foo(a as i32);
    bar(a as i32, b as i32);
    b = a;
    if ((b as i32) == 0) {
        a += 1;
    }
    return (a as i32) + (b as i32);
}
