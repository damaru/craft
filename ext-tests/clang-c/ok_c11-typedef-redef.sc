// source: refs/rust/src/llvm-project/clang/test/Sema/c11-typedef-redef.c
// tags: sema c11
// review: ok
// c-note: upstream checks C11 typedef redefinition: redeffing typedef int type
// (and local type2) to the same type is accepted, but redefining a
// variably-modified typedef vla/vla3 is an error. SafeC type aliases cannot be
// redefined, so the repeated aliases collapse to one each: type = i32,
// type2 = i32 (local typedefs become file-scope aliases, block-scoped types
// are E399), vla2 is an array type depending on a parameter so it becomes a
// plain [1]i32 alias used read-only. The VLA-redefinition error cases are
// made well formed by the collapse. No `test` name is used (reserved).
// main is added (C test has none).
type type_alias = i32;
type type2_alias = i32;
type vla2_t = [1]i32;

fn f(n: i32) -> i32 {
    var a: type_alias = 3;
    var b: type2_alias = 4;
    var v: vla2_t = [0, ..];
    v[0] = n;
    return a + b + v[0];
}

fn main() -> i32 {
    if (f(5) != 12) { return 1; }
    return 0;
}
