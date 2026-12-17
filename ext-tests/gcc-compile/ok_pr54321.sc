// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr54321.c
// tags: portable c89
// c-note: the zero-length member s[0] is widened to [1]c_char
// c-note: (indexing a [0] member is E300). 255 is spelled as -1 in
// c-note: c_char (the same byte, in literal range). a is a var
// c-note: global; the field address and stores are inside unsafe.
struct S {
    s: [1]c_char
}
var a: ptr S = null;
fn foo() -> void {
    unsafe {
        var b: ptr c_char = (&(*a).s[0]) as ptr c_char;
        var c: i32 = 0;
        b[0 as usize] = 0 as c_char;
        while (true) {
            c += 1;
            if (c >= 9) {
                break;
            }
            b[c as usize] = (0 - 1) as c_char;
        }
    }
}
