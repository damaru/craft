// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr72742.c
// tags: portable c89
// c-note: The label and goto are kept inside unsafe, with the label
// c-note: before the block. c %= a < 0 becomes a modulo by the bool
// c-note: value cast to c_ushort. *y in the ternary is read into a
// c-note: temp. a += (va != 0) ? (va = a) : 0 is sequenced. The dead
// c-note: y = &va after the goto is dropped. The uninitialised fx
// c-note: and va are zero-initialised. Globals a, b and c are
// c-note: accessed inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: c_ushort = 0 as c_ushort;
fn foo(x: i32, y: ptr c_ushort) -> void {
    unsafe {
        var fx: i32 = 0;
        lab: ;
        {
            var va: c_ushort = 0 as c_ushort;
            if (x != 0) {
                c = (c % ((a < 0) as c_ushort));
                while (c < (17 as c_ushort)) {
                    c = (c + (1 as c_ushort));
                }
                b = (b & fx);
                var condv: i32 = 0;
                if (b != 0) {
                    condv = (*y as i32);
                }
                if ((a & condv) != 0) {
                    va = (va / (3 as c_ushort));
                    if (va != (0 as c_ushort)) {
                        va = (a as c_ushort);
                        a = (a + (va as i32));
                    }
                }
                a = (((va != (0 as c_ushort)) && (a != 0)) as i32);
                goto lab;
            }
        }
    }
}
