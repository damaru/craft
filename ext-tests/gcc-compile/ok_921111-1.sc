// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921111-1.c
// tags: portable c89
// c-note: vpt/vct/npt become type aliases; struct n is named n_s
// c-note: and the global array np (same name as struct np) is
// c-note: renamed np_arr. Uninitialized locals are zero-initialized
// c-note: (l stays 0 when dp->di >= 0, matching the C read of an
// c-note: uninitialized local only as a check-mode value). All
// c-note: dereferences, the global accesses and the &dp->d->py[...]
// c-note: address are inside unsafe. g is extern C; the K&R
// c-note: parameter is typed, and f (implicit int) returns 0.
struct vp {
    wa: i32
}
type vpt = ptr vp;
struct vc {
    o: i32,
    py: [8]vpt
}
type vct = ptr vc;
struct n_s {
    a: i32
}
struct nh {
    x: i32
}
struct np {
    d: vct,
    di: i32
}
type npt = ptr np;
extern "C" {
    fn g() -> i32;
}
var ps: i32 = 0;
var xhp: nh = nh { x: 0 };
var np_arr: [3]n_s = [n_s { a: 0 }, n_s { a: 0 }, n_s { a: 0 }];
fn f(dp: npt) -> i32 {
    var py: ptr vpt = null;
    var a: i32 = 0;
    var l: i32 = 0;
    var o: i32 = 0;
    unsafe {
        a = (*(*dp).d).o;
        if ((*dp).di < 0) {
            l = ps;
        }
    }
    if ((o & 3) != 0) {
        g();
    }
    unsafe {
        xhp.x = a;
        py = (&(*(*dp).d).py[(*dp).di as usize]) as ptr vpt;
    }
    var psv: i32 = 0;
    unsafe {
        psv = ps;
    }
    if ((o + l) > psv) {
        unsafe {
            np_arr[2 as usize].a = (*py[1 as usize]).wa;
        }
    }
    return 0;
}
