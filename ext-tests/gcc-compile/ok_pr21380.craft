// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr21380.c
// tags: portable c89
// c-note: uninitialized locals are zero-initialized. Later loops
// c-note: use distinct counters (i2, i3) to avoid redeclaration.
// c-note: mindiff < 0.0 widens mindiff with as f64. The ternary
// c-note: (Stangent ? deltay : 0.0) is sequenced as if/else.
extern "C" {
    fn bar() -> void;
}
fn foo(diff: ptr i32) -> void {
    var deltay: f64 = 0.0;
    var Stangent: i32 = 0;
    var mindiff: i32 = 0;
    var Sflipped: i32 = 0;
    var Sturn: i32 = 0;
    var Snofit: i32 = 0;
    Sturn = 1;
    if (Sturn != 0) {
        Stangent = 1;
    }
    if (Sturn != 0) {
        Sflipped = 0;
        Snofit = 1;
        while (Snofit != 0) {
            Snofit = 0;
            mindiff = 0;
            for (var i: i32 = 0; i < 4; i += 1) {
                unsafe {
                    mindiff = diff[i];
                }
            }
            while ((Snofit == 0) && ((mindiff as f64) < 0.0)) {
                var nd: f64 = 0.0;
                if (Stangent != 0) {
                    nd = deltay;
                } else {
                    nd = 0.0;
                }
                deltay = nd;
                if (deltay < 0.0) {
                    Snofit = 1;
                }
                for (var i2: i32 = 0; i2 < 4; i2 += 1) {
                }
            }
            if (Snofit != 0) {
                if (Sflipped != 0) {
                    break;
                }
            }
        }
        if (Snofit != 0) {
            bar();
        }
    }
}
