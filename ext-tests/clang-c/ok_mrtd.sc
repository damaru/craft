// source: refs/rust/src/llvm-project/clang/test/Sema/mrtd.c
// tags: sema mrtd calling-convention
// review: fixed read-only descriptor globals a_desc..d_desc became const (E401)
// c-note: upstream is a -verify matrix for -mrtd / stdcall vs cdecl
// redeclarations: plain-vs-stdcall function redeclarations error unless
// -DMRTD, stdcall on variadic functions warns, and extern function-
// pointer variables a/b/c/d redeclared with a different convention
// error or warn. SafeC has no calling conventions, no variadic
// functions and no function-pointer globals (global/local ptr does not
// lower), so each conflicting redeclaration is folded to one well-
// formed plain definition keeping the shape: nonvariadic1/2 as plain
// fns (the second stdcall declaration becomes the definition),
// variadic keeps its fixed parameter with the ... tail dropped, and
// a/b/c/d become i32 descriptors (0 cdecl/nonvariadic, 1 stdcall) set
// by the second declaration's convention, so the MRTD and non-MRTD
// diagnostics both disappear. main is added for run mode (upstream is
// -fsyntax-only) calling the functions and asserting the descriptors.
fn nonvariadic1(a: i32, b: i32, c: i32) -> void {
    var n: i32 = a + b + c;
}

fn nonvariadic2(a: i32, b: i32, c: i32) -> void {
}

fn variadic(a: i32) -> void {
}

const a_desc: i32 = 1;
const b_desc: i32 = 0;
const c_desc: i32 = 1;
const d_desc: i32 = 0;

fn call_nonvariadic(a: i32, b: i32, c: i32) -> i32 {
    nonvariadic1(a, b, c);
    nonvariadic2(a, b, c);
    variadic(a);
    return a + b + c;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (call_nonvariadic(1, 2, 3) != 6) { bad += 1; }
    if (a_desc != 1) { bad += 1; }
    if (b_desc != 0) { bad += 1; }
    if (c_desc != 1) { bad += 1; }
    if (d_desc != 0) { bad += 1; }
    return bad;
}
