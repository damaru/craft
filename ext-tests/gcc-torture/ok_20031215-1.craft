// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031215-1.c
// tags: portable c89 needs-libc
// c-note: the const pointer a is rebuilt as a local ptr inside each test
// c-note: function (item-level pointer initialisers need const casts);
// c-note: a->ch[a->l] field/index access becomes (*ap).ch[...] in unsafe.
struct pstr { c: i32, l: i32, ch: [3]c_char }
const ao: pstr = pstr { c: 2, l: 2, ch: [('O' as c_char), ('K' as c_char), (0 as c_char)] };
fn test1() -> void {
    var ap: ptr pstr = (&ao) as ptr pstr;
    unsafe {
        if ((*ap).ch[(*ap).l as usize] != (0 as c_char)) {
            (*ap).ch[(*ap).l as usize] = 0 as c_char;
        }
    }
}
fn test2() -> void {
    var ap: ptr pstr = (&ao) as ptr pstr;
    unsafe {
        if ((*ap).ch[(*ap).l as usize] != (0 as c_char)) {
            (*ap).ch[(*ap).l as usize] = (0 - 1) as c_char;
        }
    }
}
fn test3() -> void {
    var ap: ptr pstr = (&ao) as ptr pstr;
    unsafe {
        if ((*ap).ch[(*ap).l as usize] != (0 as c_char)) {
            (*ap).ch[(*ap).l as usize] = 1 as c_char;
        }
    }
}
fn main() -> i32 {
    test1();
    test2();
    test3();
    return 0;
}
