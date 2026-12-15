// `meta.type_of` of a body-local declaration.  A `comptime fn` body is interpreted,
// never typed, so nothing else records the declared type on a `const`/`let`
// binder and the query reported `E399: 'y' has no type yet`.  The interpreter
// now records the statement's declared type on every binder when the
// declaration runs -- the same HirTy the typer records on a run-time binding --
// so the paths that need the Type itself (sizeof, variants_of, type_name) work
// for a body local exactly as they do for a parameter.
use m = include("../../std/meta.sc");

enum E { A, B, C }

comptime fn sz_local() -> usize {
    const y: i32 = 5;
    const U: type = m.type_of(y);
    return sizeof(U);
}

comptime fn variants_local() -> usize {
    const v: E = E.A;
    const U: type = m.type_of(v);
    const vs: []m.Variant = m.variants_of(U);
    return vs.len;
}

comptime fn name_local() -> str(static) {
    const y: u64 = 5;
    const U: type = m.type_of(y);
    return m.type_name(U);
}

const A: usize = sz_local();
const B: usize = variants_local();
const S: str(static) = name_local();

m.assert(A == 4, "sizeof(type_of(body-local i32))");
m.assert(B == 3, "variants_of(type_of(body-local enum))");
m.assert(S == "u64", "type_name(type_of(body-local u64))");

fn main() -> i32 {
    return 0;
}
