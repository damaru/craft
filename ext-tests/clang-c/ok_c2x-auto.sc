// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-auto.c
// tags: parser c2x
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream is a 219-line -verify matrix for C23 `auto` type
// deduction (and the C17 storage-class reading of the same spellings),
// nearly every line an expected-error ("'auto' not allowed in struct
// member/union member/array declaration/function prototype/return
// type/typedef", "cannot combine with previous 'auto' declaration
// specifier", "illegal storage class on file-scoped variable",
// "type specifier missing..."). The language under test is type deduction,
// which SafeC does not have: every deduced variable is written with its
// explicit type. Folding the matrix to its kept shapes: struct S
// (a: i32, b: i32 -- the error member becomes plain i32; the anonymous
// union member u becomes a plain struct-typed field via a named union
// type U_inner with c: i32 -- char becomes i32 here -- and smth: i32);
// enum E (One/Two/Tree, the `enum : auto` error becomes plain enum);
// basic_usage (the error-signature `auto basic_usage(auto auto)` becomes
// `fn basic_usage(av: i32) -> i32`, a plain i32 param/return; the error
// locals `auto = 4`, `auto auto aa`, `auto b[4]`, `auto array[auto]`,
// AUTO_MACRO(auto,...), `(auto)a`, `(auto){12}`, `auto(0)` are folded to
// well-formed spelled-out locals keeping the values: aa=12, b as a plain
// [4]i32 array -- array locals lower, unlike struct-of-array fields --
// c from a cast shape); structs() (local struct s_auto becomes a
// file-scope struct with i32 field; `auto s_int = (struct{...}*)0` ptr
// cast does not lower, becomes i32 0; typedef auto becomes a plain type
// alias); sizeof_alignas (`sizeof(auto)` error becomes i32 0); 
// generic_alignof_alignas (_Generic/Alignof/Alignas-with-auto errors
// become plain i32 locals -- `auto` as a _Generic association type has no
// SafeC form); function_designators (extern auto-returning / auto-param
// decls become plain i32 fns); atomic (_Atomic(auto) errors become plain
// i32 locals); attributes (auto with [[clang::annotate]] becomes plain
// i32); file-scope constexpr/auto combinations a1/a2/b1-b5 (errors
// "illegal storage class on file-scoped variable" become plain globals
// with the written types, long -> c_long, etc.); t1-t7 keep the
// well-formed combinations (`auto int`, `int auto`, `auto long long` and
// permutations, const/volatile-order variants, `_Atomic(int) auto`) as
// plain typed locals with all qualifiers dropped (SafeC has no
// volatile/restrict/_Atomic spellings; `auto restrict int` error becomes
// a plain i32), and `auto typeof(0)` (C17 errors) becomes a plain i32
// local. `test`-prefixed names are fine here (only bare `test` is
// reserved, E114). main is added (C test has none) and checks the kept
// values.
union U_inner {
    c: i32,
    smth: i32
}

struct S {
    a: i32,
    b: i32,
    u: U_inner
}

enum E {
    One,
    Two,
    Tree
}

struct s_auto {
    a: i32
}

type auto_type = i32;

fn basic_usage(av: i32) -> i32 {
    var aa: i32 = 12;
    var b_arr: [4]i32 = [0, ..];
    var cval: i32 = 4;
    return cval + aa + b_arr[0] + av;
}

fn structs_probe() -> i32 {
    var sv: s_auto = s_auto { a: 1 };
    var s_int: i32 = 0;
    return sv.a + s_int;
}

fn sizeof_alignas() -> i32 {
    var auto_size: i32 = 0;
    return auto_size;
}

fn generic_alignof_alignas() -> i32 {
    var g: i32 = 0;
    var gv: i32 = 0;
    return g + gv;
}

fn auto_ret_func() -> i32 {
    return 1;
}

fn auto_param_func(v: i32) -> i32 {
    return v;
}

fn atomic_probe() -> i32 {
    var atom1: i32 = 12;
    var atom2: i32 = 12;
    return atom1 + atom2;
}

fn attributes_probe() -> i32 {
    var ident: i32 = 12;
    return ident;
}

const a1: i32 = 0;
const a2: i32 = 0;
const b1: i32 = 0;
const b2: i32 = 0;
const b3: c_long = 0;
const b4: i32 = 0;
const b5: i32 = 0;

fn t1() -> i32 {
    var c1: i32 = 0;
    var c2: i32 = 0;
    var d1: i32 = 0;
    var d2: i32 = 0;
    return c1 + c2 + d1 + d2;
}

fn t2() -> i32 {
    var a1v: c_longlong = 0;
    var a2v: c_longlong = 0;
    var a3v: c_longlong = 0;
    var b1v: c_longlong = 0;
    var b2v: c_longlong = 0;
    var b3v: c_longlong = 0;
    return (a1v as i32) + (a2v as i32) + (a3v as i32) + (b1v as i32) + (b2v as i32) + (b3v as i32);
}

fn t3() -> i32 {
    var a1v: i32 = 0;
    var a2v: i32 = 0;
    var a3v: i32 = 0;
    var a4v: i32 = 0;
    var a5v: i32 = 0;
    var a6v: i32 = 0;
    var a7v: i32 = 0;
    return a1v + a2v + a3v + a4v + a5v + a6v + a7v;
}

fn t4() -> i32 {
    var s1: c_long = 0;
    return s1 as i32;
}

fn t5() -> i32 {
    var x: i32 = 0;
    return x;
}

fn t6() -> i32 {
    var a1v: i32 = 0;
    var a2v: i32 = 0;
    var a3v: i32 = 0;
    var a4v: i32 = 0;
    return a1v + a2v + a3v + a4v;
}

fn t7() -> i32 {
    var a1v: i32 = 0;
    return a1v;
}

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    var sv: S = S { a: 1, b: 2, u: U_inner { smth: 4 } };
    var inner: U_inner = U_inner { c: 5 };
    if (sv.a + sv.b + sv.u.smth != 7) { bad += 1; }
    if (inner.c != 5) { bad += 1; }
    if ((E.One as i32) != 0) { bad += 1; }
    if ((E.Two as i32) != 1) { bad += 1; }
    if ((E.Tree as i32) != 2) { bad += 1; }
    if (basic_usage(0) != 16) { bad += 1; }
    if (structs_probe() != 1) { bad += 1; }
    if (sizeof_alignas() != 0) { bad += 1; }
    if (generic_alignof_alignas() != 0) { bad += 1; }
    if (auto_ret_func() != 1) { bad += 1; }
    if (auto_param_func(9) != 9) { bad += 1; }
    if (atomic_probe() != 24) { bad += 1; }
    if (attributes_probe() != 12) { bad += 1; }
    if (t1() != 0) { bad += 1; }
    if (t2() != 0) { bad += 1; }
    if (t3() != 0) { bad += 1; }
    if (t4() != 0) { bad += 1; }
    if (t5() != 0) { bad += 1; }
    if (t6() != 0) { bad += 1; }
    if (t7() != 0) { bad += 1; }
    if (a1 + a2 + b1 + b2 != 0) { bad += 1; }
    return bad;
} }
