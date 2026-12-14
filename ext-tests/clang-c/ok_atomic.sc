// source: refs/rust/src/llvm-project/clang/test/Parser/atomic.c
// tags: parser c11 c99
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `atomic_int_array` kept mutable; earlier review: the c-note said "array return" where the C declaration returns `int *const`; corrected to a pointer return folded to i32
// c-note: upstream (a -verify parser test) expects errors/warnings for
// _Atomic applied to atomic/qualified/function/array types and duplicate
// _Atomic specifiers; all error declarations are dropped for ok_ because
// an ok_ test must check clean, keeping only well-formed declarations.
// SafeC has no _Atomic type and no address_space/vector_size attributes,
// so _Atomic(T) becomes T throughout: the alias spellings collapse to one
// `type` per name, the atomic-pointer typedefs become i32 slots (ptr locals
// do not lower), `_Atomic int` array becomes [3]i32, `_Atomic struct S`
// becomes a plain struct S with a field-touching global (the missing-
// semicolon quirk in C drops out), the address_space/vector_size aliases
// become plain i32, and the atomic return-type declaration becomes a
// function returning i32 (its `int *const` return folded to a plain i32
// value, since a const-qualified pointer return has no SafeC spelling). Duplicate typedef spelling (lines 4-6, 11-14,
// 21-23) collapses to one alias each; the error spellings (atomic type,
// qualified type, function, array-of-atomic) are omitted. main is added
// for run mode (the C test is -fsyntax-only with no main).
type atomic_int = i32;
type const_int = i32;
type const_atomic_int = i32;
type atomic_int_ptr = i32;
type int_atomic_ptr = i32;
type int_fn = (i32) -> i32;
type atomic_int_fn = (i32) -> i32;
type atomic_addr_space_int = i32;
type atomic_vector_int = i32;

struct S { n: i32 }

var atomic_int_array: [3]i32 = [0, 0, 0];

fn atomic_int_fn_impl(x: i32) -> i32 {
    return x;
}

fn atomic_return_type(x: i32) -> i32 {
    return x;
}

fn main() -> i32 {
    var a: atomic_int = 1;
    var b: const_atomic_int = a;
    var c: atomic_int_ptr = 0;
    var d: int_atomic_ptr = 0;
    var e: atomic_addr_space_int = 0;
    var f: atomic_vector_int = 0;
    var g: atomic_int = atomic_return_type(2);
    var atomic_s: S = S { n: 3 };
    if (g != 2) { return 1; }
    if (atomic_s.n != 3) { return 2; }
    unsafe { if (atomic_int_array[0] != 0) { return 3;  }}
    if (b + c + d + e + f != 1) { return 4; }
    return 0;
}
