// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020406-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf maps to io.printf; malloc/calloc come from
// c-note: stdlib.h and cast from ptr void inside unsafe; struct pointer
// c-note: fields, pointer indexing and writes through pointer params are
// c-note: inside unsafe; uninitialised locals are zero-initialised.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
type FFelem = c_uint;
struct DUPFFstruct { maxdeg: i32, deg: i32, coeffs: ptr FFelem }
type DUPFF = ptr DUPFFstruct;
fn FFmul(x: FFelem, y: FFelem) -> FFelem {
    return x;
}
fn DUPFFdeg(f: DUPFF) -> i32 {
    unsafe {
        return (*f).deg;
    }
}
fn DUPFFnew(maxdeg: i32) -> DUPFF {
    var ans: DUPFF = null;
    unsafe {
        ans = libc.malloc(sizeof(DUPFFstruct)) as ptr DUPFFstruct;
        (*ans).coeffs = null;
        if (maxdeg >= 0) {
            (*ans).coeffs = libc.calloc((maxdeg + 1) as usize, sizeof(c_uint)) as ptr FFelem;
        }
        (*ans).maxdeg = maxdeg;
        (*ans).deg = 0 - 1;
        return ans;
    }
}
fn DUPFFfree(x: DUPFF) -> void {
}
fn DUPFFswap(x: DUPFF, y: DUPFF) -> void {
}
fn DUPFFcopy(x: DUPFF) -> DUPFF {
    return x;
}
fn DUPFFshift_add(f: DUPFF, g: DUPFF, deg: i32, coeff: FFelem) -> void {
}
fn DUPFFexgcd(fcofac: ptr DUPFF, gcofac: ptr DUPFF, f: DUPFF, g: DUPFF) -> DUPFF {
    var u: DUPFF = null;
    var v: DUPFF = null;
    var uf: DUPFF = null;
    var ug: DUPFF = null;
    var vf: DUPFF = null;
    var vg: DUPFF = null;
    var q: FFelem = 0;
    var lcu: FFelem = 0;
    var lcvrecip: FFelem = 0;
    var p: FFelem = 0;
    var df: i32 = 0;
    var dg: i32 = 0;
    var du: i32 = 0;
    var dv: i32 = 0;
    unsafe {
        var r1: c_int = io.printf("DUPFFexgcd called on degrees %d and %d\n", DUPFFdeg(f), DUPFFdeg(g));
        if (DUPFFdeg(f) < DUPFFdeg(g)) {
            return DUPFFexgcd(gcofac, fcofac, g, f);
        }
        if (DUPFFdeg(f) != 2 || DUPFFdeg(g) != 1) {
            libc.abort();
        }
        if ((*f).coeffs[0] == 0 as c_uint) {
            return f;
        }
        p = 2 as c_uint;
        df = DUPFFdeg(f);
        if (df < 0) {
            df = 0;
        }
        dg = DUPFFdeg(g);
        if (dg < 0) {
            dg = 0;
        }
        u = DUPFFcopy(f);
        v = DUPFFcopy(g);
        uf = DUPFFnew(dg);
        (*uf).coeffs[0] = 1 as c_uint;
        (*uf).deg = 0;
        ug = DUPFFnew(df);
        vf = DUPFFnew(dg);
        vg = DUPFFnew(df);
        (*vg).coeffs[0] = 1 as c_uint;
        (*vg).deg = 0;
        while (DUPFFdeg(v) > 0) {
            dv = DUPFFdeg(v);
            lcvrecip = FFmul(1 as c_uint, (*v).coeffs[dv]);
            while (DUPFFdeg(u) >= dv) {
                du = DUPFFdeg(u);
                lcu = (*u).coeffs[du];
                q = FFmul(lcu, lcvrecip);
                DUPFFshift_add(u, v, du - dv, p - q);
                DUPFFshift_add(uf, vf, du - dv, p - q);
                DUPFFshift_add(ug, vg, du - dv, p - q);
            }
            DUPFFswap(u, v);
            DUPFFswap(uf, vf);
            DUPFFswap(ug, vg);
        }
        if (DUPFFdeg(v) == 0) {
            DUPFFswap(u, v);
            DUPFFswap(uf, vf);
            DUPFFswap(ug, vg);
        }
        DUPFFfree(vf);
        DUPFFfree(vg);
        DUPFFfree(v);
        *fcofac = uf;
        *gcofac = ug;
        return u;
    }
}
fn main() -> i32 {
    var f: DUPFF = null;
    var g: DUPFF = null;
    var cf: DUPFF = null;
    var cg: DUPFF = null;
    var h: DUPFF = null;
    f = DUPFFnew(1);
    g = DUPFFnew(2);
    unsafe {
        (*f).coeffs[1] = 1 as c_uint;
        (*f).deg = 1;
        (*g).coeffs[2] = 1 as c_uint;
        (*g).deg = 2;
    }
    var r2: c_int = io.printf("calling DUPFFexgcd on degrees %d and %d\n", DUPFFdeg(f), DUPFFdeg(g));
    h = DUPFFexgcd((&cf) as ptr DUPFF, (&cg) as ptr DUPFF, f, g);
    return 0;
}
