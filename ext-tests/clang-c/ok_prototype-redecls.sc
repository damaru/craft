// source: refs/rust/src/llvm-project/clang/test/Sema/prototype-redecls.c
// tags: sema
// review: ok
// c-note: upstream is -verify with conflicting-types errors for blapp/yarp/blarg/blerp/foo redeclarations and a warning for rintf redeclaring a builtin; ok_ must check clean so each conflicting pair collapses to one well-formed definition of that name keeping the C signature shape (blapp/yarp/blarg take i32 via a named param fn, blerp takes c_short, the second foo decl is dropped). The okay cases glerp/derp/garp (K&R/promoted compatible) keep one definition each. Void C functions become -> void SafeC helpers returning nothing; added main (C has none, -fsyntax-only) calling each void helper and rintf_c (renamed: rintf is a libm name, SafeC fn rintf -> f32 returns 1.5) checking 1.5.
fn blapp(x: i32) -> void { var y: i32 = x; y = y; }
fn yarp(x: i32) -> void { var y: i32 = x; y = y; }
fn blarg(x: i32) -> void { var y: i32 = x; y = y; }
fn blerp(x: c_short) -> void { var y: i32 = x as i32; y = y; }
fn foo(x: i32) -> void { var y: i32 = x; y = y; }
fn glerp(x: i32) -> void { var y: i32 = x; y = y; }
fn derp(x: i32) -> void { var y: i32 = x; y = y; }
fn garp(x: i32) -> void { var y: i32 = x; y = y; }
fn rintf_c(x: f32) -> f32 { return 1.5; }
fn main() -> i32 {
    blapp(1);
    yarp(2);
    blarg(3);
    var s: c_short = 4;
    blerp(s);
    foo(5);
    glerp(6);
    derp(7);
    garp(8);
    if (rintf_c(1.5) == 1.5) { return 0; }
    return 1;
}
