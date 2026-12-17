// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090328-1.c
// tags: portable c89
// c-note: volatile on state_in is dropped (no SafeC spelling). The
// c-note: switch fall-through from case 0 to case 1 is repeated in
// c-note: both arms. Union reads and the dereference write are in unsafe.
union loc {
    reg: c_uint,
    offset: i32
}
fn __frame_state_for(state_in: ptr c_char, x: i32) -> void {
    var fs: loc = loc { reg: 0 };
    var reg: i32 = 0;
    while (true) {
        match (x) {
            0 => {
                var v0: c_uint = 0;
                unsafe {
                    v0 = fs.reg;
                    *state_in = v0 as c_char;
                }
                var v1: i32 = 0;
                unsafe {
                    v1 = fs.offset;
                    *state_in = v1 as c_char;
                }
            }
            1 => {
                var w1: i32 = 0;
                unsafe {
                    w1 = fs.offset;
                    *state_in = w1 as c_char;
                }
            }
            default => { }
        }
    }
}
