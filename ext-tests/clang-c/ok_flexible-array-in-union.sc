// source: refs/rust/src/llvm-project/clang/test/Sema/flexible-array-in-union.c
// tags: sema gnu-extension
// review: fixed restored okayi/flex_extensioni/warn3, fixed the union initialisers that zeroed `b`, and added main so the file links
// c-note: upstream this file has no default-prefix diagnostics (the RUN lines
// use -verify=stock,c, so `expected-no-diagnostics` is prose): it checks that
// initialising a union flexible array member does not crash clang, and the
// gnu/microsoft/c/cpp variants only warn. SafeC has no flexible array members,
// so every `T x[]` is a fixed [1]T array, empty structs stay empty structs,
// anonymous unions/structs are named, and the excess-element initialisers are
// dropped (they are exactly what C rejects or warns about). Every struct and
// union keeps its members and the file-scope objects keep the values C accepts;
// each union initialiser names only the scalar member (C's `{10, 42}` set `b`,
// so re-listing the flexible member would override-init it back to zero), the
// well-formed `_okayi`, `_flex_extensioni` and `warn3` declarations are kept
// alongside their first forms, and main is added (upstream is -fsyntax-only)
// touching each object, since the file did not link. Member-array indexing,
// `r.x[0]`, is E600-slice HK_INDEX_BI (ISS-178), so main reads those members
// through a `ptr` built with `&member as ptr c_char`.
struct Empty { }

union U { b: i32, x: [1]c_char }
union U3 { x: [1]c_short }

struct AlreadyHiddenInner { empty: Empty, x: [1]c_char }
union AlreadyHiddenUnion { b: i32, s: AlreadyHiddenInner }
struct AlreadyHidden { a: i32, u: AlreadyHiddenUnion }

struct NotAtEndInner { a: i32, x: [1]c_short }
struct NotAtEndSU { s: NotAtEndInner, y: i32 }

struct IFUnion { x: [1]c_short, b: i32 }
struct IF { a: i32, u: IFUnion, c: i32, d: i32 }

union R { x: [1]c_char }
var r: R = R { x: [0] };

struct Name1 { a: i32, u: U }
var name1: Name1 = Name1 { a: 10, u: U { b: 42 } };

struct Name2 { a: i32, u: U }
var name2: Name2 = Name2 { a: 12, u: U { b: 13 } };

struct Okay { a: i32, x: [3]c_char }
var okay: Okay = Okay { a: 22, x: [120, 121, 122] };

struct Okay0 { a: i32, x: [1]c_char }
var okay0: Okay0 = Okay0 { a: 0, x: [0] };

struct FlexExtension { x: [3]c_char }
var flex_extension: FlexExtension = FlexExtension { x: [120, 121, 122] };

struct StillZeroSized { unused: Empty, x: [1]i32 }

struct Warn1 { a: i32, u: U }
struct Warn2 { x: [1]i32 }

struct Quiet1 { a: i32, x: [1]c_short }

union Warn3 { x: [1]c_short }

struct NotAtEnd { u: U3, y: i32 }
var not_at_end: NotAtEnd = NotAtEnd { u: U3 { x: [0] }, y: 3 };

var not_at_end_s: NotAtEndSU = NotAtEndSU { s: NotAtEndInner { a: 0, x: [0] }, y: 3 };

var i_f: IF = IF { a: 4, u: IFUnion { b: 5 }, c: 0, d: 6 };

var okayi: Okay = Okay { a: 22, x: [120, 121, 122] };
var flex_extensioni: FlexExtension = FlexExtension { x: [120, 121, 122] };

// the objects stay `var` (a const struct literal is E601, ISS-181), so every
// read of one is inside a statement-form unsafe block.
fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        if (name1.a != 10) { bad += 1; }
        if (name1.u.b != 42) { bad += 1; }
        if (name2.a != 12) { bad += 1; }
        if (okay.a != 22) { bad += 1; }
        if (okayi.a != 22) { bad += 1; }
        if (okay0.a != 0) { bad += 1; }
        if (not_at_end.y != 3) { bad += 1; }
        if (not_at_end_s.s.a != 0) { bad += 1; }
        if (not_at_end_s.y != 3) { bad += 1; }
        if (i_f.a != 4) { bad += 1; }
        if (i_f.u.b != 5) { bad += 1; }
        if (i_f.d != 6) { bad += 1; }
        // an index into a member array does not lower (ISS-178), so the
        // flexible-array members are read through a pointer instead.
        var pr: ptr c_char = (&r.x) as ptr c_char;
        if (*pr != 0) { bad += 1; }
        var po: ptr c_char = (&okay.x) as ptr c_char;
        if (*po != 120) { bad += 1; }
        var pf: ptr c_char = (&flex_extension.x) as ptr c_char;
        var pfi: ptr c_char = (&flex_extensioni.x) as ptr c_char;
        if (*pfi != 120) { bad += 1; }
        if (*pf != 120) { bad += 1; }
    }
    return bad;
}
