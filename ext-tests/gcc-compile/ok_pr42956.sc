// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42956.c
// tags: portable c89 gcc-ext
// c-note: the function-local Result/Region structs are moved to file
// c-note: scope. Their VLA members (sized by the globals ndim_/ncomp_)
// c-note: are concretised to [1] (the globals are zero at file scope;
// c-note: loop bounds still read the globals). Errors errors[ncomp_]
// c-note: likewise becomes [1]Errors. const on cint/cErrors params is
// c-note: dropped. Pointer reads/writes are inside unsafe, and the
// c-note: ireg = xreg++ update is sequenced explicitly.
type cint = i32;
struct Bounds {
}
var ndim_: i32 = 0;
var ncomp_: i32 = 0;
var selectedcomp_: i32 = 0;
var nregions_: i32 = 0;
var voidregion_: ptr void = null;
struct Errors {
    diff: f64,
    err: f64,
    spread: f64
}
type cErrors = Errors;
struct Result_s {
    avg: f64,
    err: f64,
    spread: f64,
    chisq: f64,
    xmin: [1]f64,
    xmax: [1]f64
}
struct Region_s {
    result: [1]Result_s
}
fn Split(iregion: i32, depth: i32, xregion: i32) -> void {
    var errors: [1]Errors = [Errors { diff: 0.0, err: 0.0, spread: 0.0 }];
    var comp: i32 = 0;
    var ireg: i32 = 0;
    var xreg: i32 = 0;
    ireg = iregion;
    xreg = xregion;
    while (true) {
        var nr: i32 = 0;
        unsafe {
            nr = nregions_;
        }
        if (!(ireg < nr)) {
            break;
        }
        var result: ptr Result_s = null;
        unsafe {
            var vp: ptr Region_s = voidregion_ as ptr Region_s;
            result = (&((*(vp + (ireg as usize))).result[0])) as ptr Result_s;
        }
        while (true) {
            var nc: i32 = 0;
            unsafe {
                nc = ncomp_;
            }
            if (!(comp < nc)) {
                break;
            }
            var r: ptr Result_s = null;
            var e: ptr Errors = null;
            var c: f64 = 0.0;
            var rerr: f64 = 0.0;
            var eerr: f64 = 0.0;
            unsafe {
                r = result + (comp as usize);
                e = (&errors[comp as usize]) as ptr Errors;
                c = (*e).diff;
                rerr = (*r).err;
                eerr = (*e).err;
            }
            if (rerr > 0.0) {
                unsafe {
                    (*r).err = (rerr * eerr) + c;
                }
            }
            comp += 1;
        }
        var next_ireg: i32 = xreg;
        xreg += 1;
        ireg = next_ireg;
    }
}
