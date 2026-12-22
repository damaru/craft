// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr84524.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) dropped; the asm volatile statement in
// c-note: main's loop is dropped; the CRC step is computed in i32 and
// c-note: cast back to c_ushort; the pointer parameter is copied to a
// c-note: local and indexed inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr c_ushort) -> void {
    var lp: ptr c_ushort = x;
    var i: c_ushort = 0 as c_ushort;
    unsafe {
        while (i < (256 as c_ushort)) {
            var v: c_ushort = ((i as i32) << 8) as c_ushort;
            var j: c_uchar = 0 as c_uchar;
            while (j < (8 as c_uchar)) {
                var vi: i32 = v as i32;
                if ((vi & 32768) != 0) {
                    vi = (vi << 1) ^ 0x1021;
                } else {
                    vi = vi << 1;
                }
                v = vi as c_ushort;
                j = j + (1 as c_uchar);
            }
            lp[i as usize] = v;
            i = i + (1 as c_ushort);
        }
    }
}
fn main() -> i32 {
    var a: [256]c_ushort = [0, ..];
    foo((&a[0]) as ptr c_ushort);
    var i: i32 = 0;
    while (i < 256) {
        var v: c_ushort = (i << 8) as c_ushort;
        var j: i32 = 0;
        while (j < 8) {
            var vi: i32 = v as i32;
            if ((vi & 32768) != 0) {
                vi = (vi << 1) ^ 0x1021;
            } else {
                vi = vi << 1;
            }
            v = vi as c_ushort;
            j += 1;
        }
        if (a[i] != v) {
            abort();
        }
        i += 1;
    }
    return 0;
}
