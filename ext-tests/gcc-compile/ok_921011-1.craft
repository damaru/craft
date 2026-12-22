// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921011-1.c
// tags: portable c89
// c-note: the K&R parameter is typed; uninitialized locals are
// c-note: zero-initialized. while(nb--) / while(h--) post-decrement
// c-note: uses are sequenced through a saved value; ++sy == th is
// c-note: sequenced as increment-then-compare.
fn fun(var nb: i32) -> void {
    var th: i32 = 0;
    var h: i32 = 0;
    var em: i32 = 0;
    var nlwm: i32 = 0;
    var nlwS: i32 = 0;
    var nlw: i32 = 0;
    var sy: i32 = 0;
    while (true) {
        var nbv: i32 = nb;
        nb -= 1;
        if (nbv == 0) {
            break;
        }
        while (true) {
            var hv: i32 = h;
            h -= 1;
            if (hv == 0) {
                break;
            }
            nlw = nlwm;
            while (nlw != 0) {
                if (nlwS == 1) {
                } else if (nlwS == 1) {
                }
                nlwS -= 1;
                nlw -= 1;
            }
            if (em != 0) {
                nlwS -= 1;
            }
            sy += 1;
            if (sy == th) {
                sy = 0;
            }
        }
    }
}
