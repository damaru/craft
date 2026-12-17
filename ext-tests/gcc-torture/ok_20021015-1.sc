// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021015-1.c
// tags: portable c89 needs-libc
// c-note: g_list is [1]c_char as the C initialiser lists only one byte;
// c-note: global accesses, pointer dereferences, &element/&list and pointer
// c-note: subtraction are inside unsafe; g's void* argument is null.
use libc = cinclude("stdlib.h");
var g_list: [1]c_char = [49 as c_char];
fn g(p: ptr void, list: ptr c_char, length: i32, elementPtr: ptr ptr c_char, nextPtr: ptr ptr c_char) -> void {
    unsafe {
        if (*nextPtr != ((&g_list[0]) as ptr c_char)) {
            libc.abort();
        }
        **nextPtr = 0 as c_char;
    }
}
fn main() -> i32 {
    var list: ptr c_char = null;
    var element: ptr c_char = null;
    var i: i32 = 0;
    var length: i32 = 100;
    unsafe {
        list = (&g_list[0]) as ptr c_char;
        while (true) {
            if (!(*list != 0 as c_char)) {
                break;
            }
            var prevList: ptr c_char = list;
            g(null, list, length, (&element) as ptr ptr c_char, (&list) as ptr ptr c_char);
            length = length - (((list as usize) - (prevList as usize)) as i32);
            i += 1;
        }
    }
    return 0;
}
