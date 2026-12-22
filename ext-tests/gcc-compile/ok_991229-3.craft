// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991229-3.c
// tags: portable c89
// c-note: rand is an extern "C" declaration (not in the cinclude
// c-note: subset); all m/b global accesses are inside unsafe.
// c-note: a return 0 follows the loop (the break makes it reachable).
extern "C" {
    fn rand() -> c_int;
}
var m: [8]i32 = [0, ..];
var b: [8]i32 = [0, ..];
fn main() -> i32 {
    while (true) {
        var rv: c_int = rand();
        unsafe {
            m[0] = rv as i32;
        }
        var iszero: bool = false;
        unsafe {
            iszero = m[0] == 0;
        }
        if (iszero) {
            for (var i: i32 = 0; i < 8; i += 1) {
                unsafe {
                    m[i as usize] = b[i as usize];
                }
            }
            break;
        }
    }
    return 0;
}
