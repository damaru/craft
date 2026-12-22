// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/961019-1.c
// tags: portable c89
// c-note: writes to the file-scope var array are inside unsafe. The
// c-note: second loop uses a distinct counter name and the char
// c-note: literal index '0' + i is spelled ('0' as i32) + idx2.
var _hex_value: [256]c_char = [0, ..];
fn hex_init() -> void {
    for (var idx: i32 = 0; idx < 256; idx += 1) {
        unsafe {
            _hex_value[idx] = 99 as c_char;
        }
    }
    for (var idx2: i32 = 0; idx2 < 10; idx2 += 1) {
        unsafe {
            _hex_value[('0' as i32) + idx2] = idx2 as c_char;
        }
    }
}
