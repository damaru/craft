// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030928-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if INT_MAX <= 32767 is false here, so only the else branch is
// c-note: kept. Each string literal is a named str const; the pointer
// c-note: arithmetic and indexing are inside unsafe and offsets are 0 for
// c-note: the values main passes, as in C.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const s0: str = "a1111";
const s1: str = "a1112";
const s2: str = "a1113";
const s3: str = "a1114";
const s4: str = "a1115";
const s5: str = "a1116";
const s6: str = "a1117";
const s7: str = "a1118";
fn get_addrs(x: ptr ptr const c_char, y: ptr i32) -> void {
    unsafe {
        x[0] = (raw_ptr(s0) as ptr const c_char) + ((y[0] - 65536) * 2) as isize;
        x[1] = (raw_ptr(s1) as ptr const c_char) + ((y[1] - 131072) * 2) as isize;
        x[2] = (raw_ptr(s2) as ptr const c_char) + ((y[2] - 196608) * 2) as isize;
        x[3] = (raw_ptr(s3) as ptr const c_char) + ((y[3] - 262144) * 2) as isize;
        x[4] = (raw_ptr(s4) as ptr const c_char) + ((y[4] - 327680) * 2) as isize;
        x[5] = (raw_ptr(s5) as ptr const c_char) + ((y[5] - 393216) * 2) as isize;
        x[6] = (raw_ptr(s6) as ptr const c_char) + ((y[6] - 458752) * 2) as isize;
        x[7] = (raw_ptr(s7) as ptr const c_char) + ((y[7] - 524288) * 2) as isize;
    }
}
fn main() -> i32 {
    var x: [8]ptr const c_char = [null, ..];
    var y: [8]i32 = [0, ..];
    for (var i: i32 = 0; i < 8; i += 1) {
        y[i] = 65536 * (i + 1);
    }
    get_addrs((&x[0]) as ptr ptr const c_char, (&y[0]) as ptr i32);
    for (var ii: i32 = 0; ii < 8; ii += 1) {
        unsafe {
            if (*x[ii] != ('a' as c_char)) {
                abort();
            }
        }
    }
    exit(0);
    return 0;
}
