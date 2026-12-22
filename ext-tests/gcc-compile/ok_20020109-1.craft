// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020109-1.c
// tags: portable c89
// c-note: the typedef struct A becomes struct A_s. bar is an extern
// c-note: "C" declaration. The while condition is sequenced each
// c-note: iteration: the (y && y->t && y->t->u) ? y : z selections (and
// c-note: the x analogue) are computed into temporaries inside unsafe,
// c-note: then the selected ->t pointers are compared. y is a var
// c-note: parameter because the loop assigns to it.
struct A_s {
    s: ptr A_s,
    t: ptr A_s,
    u: c_uint
}
extern "C" {
    fn bar(x: ptr A_s) -> void;
}
fn foo(x: ptr A_s, var y: ptr A_s, z: ptr A_s) -> void {
    while (true) {
        var cond: bool = false;
        var sel_y: ptr A_s = null;
        var sel_x: ptr A_s = null;
        unsafe {
            if (y != null && (*y).t != null && ((*(*y).t).u != (0 as c_uint))) {
                sel_y = y;
            } else {
                sel_y = z;
            }
            if (x != null && (*x).t != null && ((*(*x).t).u != (0 as c_uint))) {
                sel_x = x;
            } else {
                sel_x = z;
            }
            cond = (y != null) && ((*sel_y).t == (*sel_x).t);
        }
        if (!cond) {
            break;
        }
        unsafe {
            y = (*y).s;
        }
    }
    if (y != null) {
        bar(y);
    }
}
