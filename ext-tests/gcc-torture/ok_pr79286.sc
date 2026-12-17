// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79286.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes a plain printf extern call (the extra
// c-note: e argument is passed and ignored by the format, as in C);
// c-note: uninitialised e is zero-initialised; the empty d[][8] array is
// c-note: concretised to [1][8] because its only access sits in the dead
// c-note: while (a && c++) body (a is 0 and never assigned), written as a
// c-note: structured loop; the huge index is composed in u64.
var a: i32 = 0;
var c: i32 = 0;
var d: [1][8]i32 = [[0, 0, 0, 0, 0, 0, 0, 0]];
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 {
    var e: i32 = 0;
    var fmt: [4]c_char = ['%' as c_char, 'd' as c_char, '\n' as c_char, 0 as c_char];
    unsafe {
        for (var b1: i32 = 0; b1 < 4; b1 += 1) {
            var dummy: i32 = printf((&fmt[0]) as ptr const c_char, b1, e) as i32;
            var sink: i32 = dummy;
            if (sink == 0) {
                sink = 0;
            }
            while (true) {
                if (a == 0) {
                    break;
                }
                var oldc: i32 = c;
                c += 1;
                if (oldc == 0) {
                    break;
                }
                var huge: u64 = (3 as u64) * (100000 as u64) * (100000 as u64) * (100000 as u64) * (100 as u64);
                e = d[huge as usize][0];
            }
        }
    }
    return 0;
}
