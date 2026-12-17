// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37207.c
// tags: portable c89
// c-note: for (0; 1; ++l_889) becomes while(true) with the increment
// c-note: at the end of the body; the discarded init expression 0
// c-note: has no effect.
extern "C" {
    fn func_81(a: i32) -> i32;
    fn func_98(a: i32) -> void;
}
fn func_18(t: i32) -> void {
    var l_889: c_uint = 0;
    var l_895: i32 = 1;
    while (true) {
        var t1: i32 = 0;
        if (func_81(1) != 0) {
            var rhs: i32 = l_895;
            if (rhs == 0) {
                rhs = 1;
            }
            if ((1 & (t % rhs)) != 0) {
                t1 = 1;
            }
        }
        func_98(t1);
        l_895 = 0;
        l_889 += 1;
    }
}
