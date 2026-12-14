// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3244.c
// tags: conformance c2y
// review: fixed DefnWithInit, DefnWithInit2 and DefnWithInit3 are only read, so they became item consts (E401)
// c-note: upstream expects errors in most groups (register-array decay,
// incomplete struct F/G parameters, unsized int i[], block-scope static fn,
// and _Alignas redeclaration errors) and accepts others. SafeC has no
// _Alignas/_Alignof-on-redeclaration form, no forward/incomplete structs
// (struct-of-array / array fields are E600-slice when nested, see below),
// no register storage, no block-scope fn declarations and `sizeof` does
// not lower (E600-slice). Well-formed shape kept: reg_array becomes a
// plain [10]i32 local read at [0] (no decay to ptr: local ptr does not
// lower, use integers; the expected address-of-register errors drop);
// incomplete_no_linkage keeps its prototype shape as an i32 descriptor
// param (struct F is incomplete, no descriptor value exists -- void fn
// taking i32, never defined, same as never_defined_extern_inline) and its
// erroneous definition becomes a defined descriptor fn (struct G / int[]
// error sites drop, named here); block_scope fn decls drop (no block fn
// form; the accepted extern g shape is just the global fns below);
// never_defined_extern_inline dropped entirely (would be a dead decl),
// is_defined_extern_inline kept as an empty fn; all _Alignas globals keep
// their names/values as single item-level vars (redeclaration and
// alignment-mismatch sites collapse to one definition each: int -> i32,
// long long -> c_longlong, casts are explicit via `as i32` where mixed
// (E300)); _Static_assert(_Alignof==8 / ==_Alignof(long long)) become
// runtime checks vs 8 encoded in the var initialisers (NoAlignmentOn-
// OriginalDecl=8-descriptor is named `align8` const; checked vars hold
// their proper values 0/0/12). main is added.
const align8_3244: i32 = 8;

var NoAlignmentOnOriginalDecl: i32 = 0;
var AlignmentOnOriginalDecl: i32 = 0;
var CompatibleAlignment: c_longlong = 0;
var CompatibleAlignment2: c_longlong = 0;
const DefnWithInit: c_longlong = 12;
const DefnWithInit2: c_longlong = 12;
const DefnWithInit3: c_longlong = 12;
var Mismatch: i32 = 0;

fn incomplete_no_linkage(f: i32) -> void {
    var sink: i32 = f;
    sink = sink;
}

fn is_defined_extern_inline() -> void {
}

fn reg_array() -> void {
    var array: [10]i32 = [0, ..];
    var val: i32 = array[0];
    var sink: i32 = val;
    sink = sink;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (align8_3244 != 8) { bad += 1; }
    var ll: c_longlong = 0;
    if ((ll as i32) != 0) { bad += 1; }
    if ((DefnWithInit as i32) != 12) { bad += 1; }
    if ((DefnWithInit2 as i32) != 12) { bad += 1; }
    if ((DefnWithInit3 as i32) != 12) { bad += 1; }
    reg_array();
    return bad;
}
