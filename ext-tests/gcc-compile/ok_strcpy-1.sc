// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/strcpy-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strcpy is rewritten as cinclude string.h
// c-note: strcpy (incidental builtin); the STACK tag is kept
// c-note: as the struct name, globals stack/level are renamed
// c-note: stack_arr/level_g and accessed in unsafe.
use st = cinclude("string.h");
struct STACK {
    str: [20]c_char
}
var stack_arr: [15]STACK = [STACK { str: [0, ..] }, ..];
var level_g: i32 = 0;
fn rezero() -> void {
    var dest: ptr c_char = null;
    unsafe {
        level_g = 0;
        dest = (&stack_arr[level_g as usize].str[0]) as ptr c_char;
    }
    st.strcpy(dest, "");
}