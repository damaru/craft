// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sound.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the dg-require-stack-size line is dropped. write is an
// c-note: extern "C" declaration using usize for __SIZE_TYPE__.
// c-note: The comma expression in the loop body is sequenced;
// c-note: the array decays via (&audio[0]) as ptr void in unsafe.
extern "C" {
    fn write(fd: c_int, buf: ptr void, count: usize) -> c_int;
}
fn main() -> i32 {
    var audio: [8192]c_char = [0, ..];
    for (var i: i32 = 0; i < 4095; i += 1) {
        unsafe {
            audio[i as usize] = ((i / 8) as c_char);
            audio[(8191 - i) as usize] = ((i / 8) as c_char);
        }
    }
    var bp: ptr void = null;
    unsafe {
        bp = (&audio[0]) as ptr void;
    }
    while (true) {
        write(1, bp, 8192);
    }
    return 0;
}