// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr80216.c
// tags: portable c89
// c-note: The three labels and gotos are kept inside unsafe, jumping
// c-note: into the nested loop bodies exactly as in C (check mode).
// c-note: The global loop counters are sequenced as while loops with
// c-note: the step at the end of each body. if (0) becomes if
// c-note: (false). m6 is a var parameter because the body assigns it.
// c-note: The label named as is renamed as_lab (as is a keyword).
var u4: i32 = 0;
var lx: i32 = 0;
var e0: i32 = 0;
var zy: i32 = 0;
var pz: i32 = 0;
fn tb(var m6: i32) -> void {
    unsafe {
        pz = 0;
        while (pz < 1) {
            zy = 0;
            while (zy < 1) {
                u4 = 0;
                while (u4 < 1) {
                    e0 = 0;
                    while (e0 < 1) {
                        as_lab: ;
                        while (true) {
                        }
                        e0 = (e0 + 1);
                    }
                    u4 = (u4 + 1);
                }
                zy = (zy + 1);
            }
            if (e0 != 0) {
                goto ql;
            }
            if (false) {
                o3: ;
                lx = 0;
                while (lx < 1) {
                    m6 = (m6 | lx);
                    if (m6 == 0) {
                        lx = 0;
                    }
                    ql: ;
                    lx = (lx + 1);
                }
                goto as_lab;
            }
            pz = (pz + 1);
        }
        goto o3;
    }
}
