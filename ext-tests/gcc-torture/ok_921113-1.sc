// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921113-1.c
// tags: portable c89 needs-libc
// c-note: Array parameters decay to ptr as in C; limit[1] and pos[0] go
// c-note: through explicit pointer arithmetic/deref in unsafe, as does
// c-note: list[0].wsx. The unused gitt block is kept as a local. The
// c-note: float tables pos/limit are var globals (float const items
// c-note: are E603) and their addresses are taken inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

struct struct_list { wsx: f32 }
type list_t = ptr struct_list;
struct vector_t { x: f32, y: f32 }
fn w(x: f32, y: f32) -> void {}
fn f1(x: f32, y: f32) -> void {
    if (x != 0.0 || y != 0.0) { abort(); }
}
fn f2(x: f32, y: f32) -> void {
    if (x != 1.0 || y != 1.0) { abort(); }
}
var pos: [1]vector_t = [vector_t { x: 0.0, y: 0.0 }];
var limit: [2]vector_t = [vector_t { x: 0.0, y: 0.0 }, vector_t { x: 1.0, y: 1.0 }];
fn gitter(count: i32, posp: ptr vector_t, list: list_t, nww: ptr i32, limitp: ptr vector_t, r: f32) -> void {
    var gitt: [128][128]i32 = [[0, ..], ..];
    var lim0x: f32 = 0.0;
    var lim0y: f32 = 0.0;
    var lim1x: f32 = 0.0;
    var lim1y: f32 = 0.0;
    var d: f32 = 0.0;
    unsafe {
        lim0x = (*limitp).x;
        lim0y = (*limitp).y;
        var lp: ptr vector_t = limitp + 1;
        lim1x = (*lp).x;
        lim1y = (*lp).y;
        *nww = 0;
        d = (*posp).x;
    }
    f1(lim0x, lim0y);
    f2(lim1x, lim1y);
    if (d <= 0.0) {
        w(d, r);
        if (d <= r * 0.5) {
            w(d, r);
            unsafe { (*list).wsx = 1.0; }
        }
    }
}
fn main() -> i32 {
    var nww: i32 = 0;
    var lst: struct_list = struct_list { wsx: 0.0 };
    var posp: ptr vector_t = null;
    var limp: ptr vector_t = null;
    unsafe { posp = (&pos[0]) as ptr vector_t; limp = (&limit[0]) as ptr vector_t; }
    gitter(1, posp, (&lst) as ptr struct_list, (&nww) as ptr i32, limp, 1.0);
    exit(0);
    return 0;
}
