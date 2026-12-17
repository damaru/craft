// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990524-1.c
// tags: portable c89 needs-libc
// c-note: loop is renamed loop_fn; the switch becomes match on the
// c-note: copied char as i32 (0, '"' and '\\' arms), the goto loopDone
// c-note: becomes break, the pz[-1]/pzDta[-1] accesses and the two
// c-note: post-increments are sequenced in unsafe, and the pointer
// c-note: differences at the end use usize casts.
var a: [6]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, 0];
var b: [6]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, 0];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn loop_fn(var pz: ptr c_char, var pzDta: ptr c_char) -> void {
    while (true) {
        var ch: c_char = 0;
        unsafe {
            ch = *pzDta;
            *pz = ch;
            pz = pz + 1;
            pzDta = pzDta + 1;
        }
        match (ch as i32) {
            0 => { break; }
            34 | 92 => {
                unsafe {
                    *(pz - 1) = '\\' as c_char;
                    var src: c_char = *(pzDta - 1);
                    *pz = src;
                    pz = pz + 1;
                }
            }
            default => { }
        }
    }
    unsafe {
        var da: usize = (((&a[0]) as ptr c_char) as usize) - (pz as usize);
        var db: usize = (((&b[0]) as ptr c_char) as usize) - (pzDta as usize);
        if (da != db) {
            abort();
        }
    }
}
fn main() -> i32 {
    unsafe {
        loop_fn((&a[0]) as ptr c_char, (&b[0]) as ptr c_char);
    }
    exit(0);
    return 0;
}
