// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-bpf-btf-type-id.c
// tags: sema
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `tmp` kept mutable; earlier review: valid3 uses the flattened f1 (tmp.f1[4] in C) instead of f2; note corrected
// c-note: upstream is -fsyntax-only -verify (bpf triple): invalid1
// (non-constant type argument) and invalid2 (too many arguments) are
// expected-errors; valid1..3 are clean. An ok_ file must check clean,
// so __builtin_btf_type_id becomes a stub fn(a: i32, b: i32) -> i32
// returning b; the expected-error arity normalises to two arguments
// (invalid2's third 1 is dropped) and invalid1's literal 1 type argument
// becomes the handle 0. The anonymous struct tmp { char f1[100]; int
// f2; } becomes a named struct with the char array field flattened to a
// scalar (struct-of-array / array fields on structs do not lower; an
// i8 scalar stands in for f1[100]) at item level, since item-level
// globals are fine for a scalar struct; &tmp and tmp.f1[4] become the
// handle 0 and the flattened f1 scalar respectively (f2 is unused). valid/valid function names and
// return types are kept; the C file has no main, so fn main() -> i32
// is added and returns 0.
struct tmp_t { f1: i8, f2: i32 }

var tmp: tmp_t = tmp_t { f1: 0, f2: 0 };

fn builtin_btf_type_id(a: i32, b: i32) -> i32 { return b; }

fn invalid1() -> i32 { return builtin_btf_type_id(0, 0); }
fn invalid2() -> i32 { return builtin_btf_type_id(1, 1); }
fn valid1() -> i32 { return builtin_btf_type_id(0, 0); }
fn valid2() -> i32 { return builtin_btf_type_id(0, 1); }
fn valid3() -> i32 { unsafe { return builtin_btf_type_id(tmp.f1 as i32, 10); } }

fn main() -> i32 {
    var n: i32 = 0;
    n += invalid1();
    n += invalid2();
    n += valid1();
    n += valid2();
    n += valid3();
    if (n != 12) { return 1; }
    return 0;
}
