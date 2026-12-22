// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021219-1.c
// tags: portable c89
// c-note: string literal kept in a c_char array; pointer increment and
// c-note: dereferences are inside unsafe; pointer truthiness becomes != 0.
fn foo(p1: ptr c_char, p2: ptr ptr c_char) -> void {
}
fn main() -> i32 {
    var s: [11]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, ' ' as c_char, '{' as c_char, ' ' as c_char, 'x' as c_char, 'x' as c_char, ' ' as c_char, '}' as c_char, 0 as c_char];
    var ptr: ptr c_char = (&s[0]) as ptr c_char;
    unsafe {
        ptr = ptr + 5;
    }
    foo(ptr, (&ptr) as ptr ptr c_char);
    unsafe {
        while (((*ptr) as i32 != 0) && (((*ptr) == (13 as c_char)) || ((*ptr) == (32 as c_char)))) {
            ptr = ptr + 1;
        }
    }
    return 0;
}
