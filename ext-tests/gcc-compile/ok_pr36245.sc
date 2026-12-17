// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36245.c
// tags: portable c89
// c-note: the extern buf1/buf2 arrays become defined var globals. p steps
// c-note: inside unsafe; p - buf1 is spelled as a usize subtraction of the
// c-note: cast pointers inside unsafe. Char reads widen to i32.
var buf1: [10]c_char = [0, ..];
var buf2: [10]c_char = [0, ..];
extern "C" {
    fn b(i: i32, j: i32, w: i32) -> void;
}
fn a() -> void {
    var p: ptr c_char = null;
    unsafe {
        p = (&buf1[0]) as ptr c_char;
    }
    for (var j: i32 = 0; j < 10; j += 1) {
        for (var i: i32 = 0; i < 10; i += 1) {
            var w: i32 = 0;
            unsafe {
                w = *p as i32;
            }
            if (w != 1) {
                unsafe {
                    var bufs: ptr c_char = (&buf1[0]) as ptr c_char;
                    var idx: i32 = ((p as usize) - (bufs as usize)) as i32;
                    w = buf2[idx as usize] as i32;
                }
                b(i * 2 + 1, j, w);
            }
            unsafe {
                p = p + 1;
            }
        }
    }
}
