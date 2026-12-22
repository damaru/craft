// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921109-1.c
// tags: portable c89
// c-note: typedef names p and t become struct tags p_s and t_s
// c-note: (a struct tag and a variable share a namespace, so the
// c-note: local t variable p is renamed p_var and the global t
// c-note: variable i is renamed i_val). Globals are read/written
// c-note: inside unsafe; e -= 3 goes through a usize cast; the
// c-note: pointer ordering op > e is sequenced through a bool temp;
// c-note: *++e is sequenced as step-then-store. g is extern C.
struct p_s {
    x: f64,
    y: f64
}
struct t_s {
    s: i32,
    r: f32
}
extern "C" {
    fn g() -> i32;
}
var e: ptr t_s = null;
var i_val: t_s = t_s { s: 0, r: 0.0 };
var i1: i32 = 0;
fn f(op: ptr t_s) -> i32 {
    var i2: i32 = 0;
    var pt: p_s = p_s { x: 0.0, y: 0.0 };
    var c: i32 = g();
    var p_var: t_s = t_s { s: 0, r: 0.0 };
    unsafe {
        i2 = (*e).r as i32;
    }
    if (c != 0) {
        unsafe {
            i_val = *e;
            e = ((e as usize) - (3 as usize)) as ptr t_s;
        }
        return 8;
    }
    var op_gt_e: bool = false;
    unsafe {
        op_gt_e = op > e;
    }
    if (op_gt_e) {
        return 1;
    }
    unsafe {
        (*op).r = pt.x as f32;
        (*op).r = pt.y as f32;
        p_var = *e;
        e = e + 1;
        (*e).r = i1 as f32;
        (*e).s = i1;
        e = e + 1;
        *e = p_var;
    }
    return 3;
}
