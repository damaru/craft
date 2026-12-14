// source: refs/rust/src/llvm-project/clang/test/Sema/fp16-sema.c
// tags: sema
// review: fixed E401: the fn-pointer globals stay `var` (a const fn pointer is E511), so every call through one is in a statement-form unsafe block
// c-note: upstream is -fsyntax-only -verify (x86_64): __fp16 cannot be a
// function parameter or return type (8 expected-errors: f, *pf, tf, kf,
// f1, *pf1, tf1 plus the K&R kf definition); the __fp16* forms (g, *pg,
// tg, kg, g1, *gf1, tg1) are clean. SafeC has no _Float16/__fp16 type
// and no fn-pointer-to-__fp16, `f16` is a reserved word so the C `f`
// becomes f_fn (the stub is named stub_v/stub_gv) and `t`/`test` are
// reserved, so __fp16 param/return types become f32 (local/global ptr
// to __fp16 does not lower; the pointer forms become plain f32
// fn-pointer types (f32) -> void and () -> f32). The upstream errors
// cannot be reproduced in an ok_ file, so it is well formed while
// keeping the shape: every declaration name/shape is kept (f->f_fn,
// g->g_fn, pf/pg globals, tf/tg typedefs, kf/kg K&R definitions become
// ordinary fns taking f32, f1/pf1/tf1 returning f32 via stub_gv and
// g1/gf1/tg1), each called once in main with an f32 zero check. main is
// added (upstream has none, -fsyntax-only). Dimensions folded:
// param-position errors (4) vs clean ptr forms (4), return-position
// errors (3) vs clean (3) -- tf1/gf1 typedefs keep both arms.
fn stub_v(p: f32) -> void { }
fn stub_gv() -> f32 { var z: f32 = 0.0; return z; }

type tf = (f32) -> void;
type tg = (f32) -> void;
type tf1 = () -> f32;
type tg1 = () -> f32;

var f_fn: (f32) -> void = stub_v;
var g_fn: (f32) -> void = stub_v;
var pf: (f32) -> void = stub_v;
var pg: (f32) -> void = stub_v;
var pf1: () -> f32 = stub_gv;
var gf1: () -> f32 = stub_gv;

fn kf(a: f32) -> void { }
fn kg(a: f32) -> void { }

fn main() -> i32 {
    var bad: i32 = 0;
    var zg: f32 = 0.0;
    var tv: tf = stub_v;
    tv(1.5);
    var tgv: tg = stub_v;
    tgv(2.5);
    var t1v: tf1 = stub_gv;
    var r1: f32 = t1v();
    if (r1 != zg) { bad += 1; }
    var t1g: tg1 = stub_gv;
    var r2: f32 = t1g();
    if (r2 != zg) { bad += 1; }
    kf(1.5);
    kg(2.5);
    // the file-scope fn pointers stay `var` (a const fn pointer is E511).
    unsafe {
        f_fn(1.5);
        g_fn(2.5);
        pf(1.5);
        pg(2.5);
        var r3: f32 = pf1();
        if (r3 != zg) { bad += 1; }
        var r4: f32 = gf1();
        if (r4 != zg) { bad += 1; }
    }
    return bad;
}
