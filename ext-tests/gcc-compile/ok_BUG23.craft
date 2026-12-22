// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG23.c
// tags: portable c89
// c-note: the static locals become file-scope var globals (read
// c-note: inside unsafe, E401). The remaining locals are zero/null
// c-note: initialised (C leaves them uninitialised). Pointer
// c-note: differences are computed through usize casts inside
// c-note: unsafe and converted back to c_char (TI-10). main falls
// c-note: off the end in C; return 0 added.
var static_char_array: [1]c_char = [0];
var static_char_pointer: ptr c_char = null;
var static_char: c_char = 0;
fn main() -> i32 {
    var char_array: [1]c_char = [0];
    var char_pointer: ptr c_char = null;
    var character: c_char = 0;
    var cp: ptr c_char = null;
    var c: c_char = 0;
    unsafe {
        c = (((cp as usize) - (((&static_char_array[0]) as ptr c_char) as usize)) as i32) as c_char;
        c = (((cp as usize) - (static_char_pointer as usize)) as i32) as c_char;
        c = (((cp as usize) - (((&static_char) as ptr c_char) as usize)) as i32) as c_char;
        c = (((cp as usize) - (((&char_array[0]) as ptr c_char) as usize)) as i32) as c_char;
        c = (((cp as usize) - (char_pointer as usize)) as i32) as c_char;
        c = (((cp as usize) - (((&character) as ptr c_char) as usize)) as i32) as c_char;
    }
    return 0;
}
