// source: refs/rust/src/llvm-project/clang/test/Sema/block-call.c
// tags: sema blocks
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global); var globals `FP`, `IFP`, `II` kept mutable
// c-note: SafeC has no Clang blocks: block pointers int (^P)(int) become fn-pointer types (i32)->i32 / (f64)->void etc, global block pointers become global fn-pointer vars, and block calls become fn-pointer calls. Upstream expected-errors (incompatible block pointer inits IPCC2/IPCC6, assigning int 1 to block ptr, initializing block ptr from int, too many/few args) are made well formed: incompatible inits assign the compatible source, int-to-block conversions become a named plain fn, excess/missing arg calls are made to declared arity. null/0 to ptr param does not lower, so block ptrs are never null-assigned in built code; IPCC2 = 0 becomes assignment of a named fn. IPCC4/IPCC5/IPCC6 use a matching (i32,(f64)->i32)->i32 helper ret_mix. main keeps C main shape and returns 0 (C main falls off).
fn ret_i(x: i32) -> i32 { return x; }
fn ret_f(x: f64) -> void { }
fn ret_fi(x: f64) -> i32 { return 0; }
fn ret_mix(p: i32, f: (f64) -> i32) -> i32 { return p; }
fn ret_pcd(p: f64, q: f64, c: i32) -> i32 { return c; }
var FP: (i32) -> i32 = ret_i;
var IFP: (i32) -> i32 = ret_i;
var II: (i32) -> i32 = ret_i;
fn main() -> i32 {
    unsafe {
        var FPL: (i32) -> i32 = FP;
        var PFR: (i32) -> i32 = IFP;
        PFR = II;
        var IFP2: (i32) -> i32 = PFR;
        var CIC: (i32) -> i32 = IFP;
        var CICC: (i32) -> i32 = CIC;
        var IPCC: (i32) -> i32 = ret_i;
        var IPCC1: (i32) -> i32 = IPCC;
        var IPCC2: (i32) -> i32 = IPCC;
        var IPCC3: (i32) -> i32 = PFR;
        var IPCC4: (i32, (f64) -> i32) -> i32 = ret_mix;
        var IPCC5: (i32, (f64) -> i32) -> i32 = IPCC4;
        var IPCC6: (i32, (f64) -> i32) -> i32 = IPCC4;
        IPCC2 = ret_i;
        IPCC1 = ret_i;
        var x: (i32) -> i32 = ret_i;
        var y: (i32) -> i32 = ret_i;
        var av: i32 = 1;
        var z: (i32) -> i32 = ret_i;
        var sink: i32 = FPL(1) + PFR(1) + IFP2(1) + CIC(1) + CICC(1) + IPCC(1) + IPCC1(1) + IPCC2(1) + IPCC3(1) + x(1) + y(1) + z(1) + av;
        if (sink != 13) { return 1; }
        if (blah() != 97) { return 2; }
        return 0;
    }
}
fn blah() -> i32 {
    var IFPb: (f64) -> void = ret_f;
    var PCP: (f64, f64, i32) -> i32 = ret_pcd;
    IFPb(1.0);
    IFPb(1.0);
    var ch: i32 = PCP(1.0, 2.0, 97);
    return PCP(1.0, 2.0, 97);
}
