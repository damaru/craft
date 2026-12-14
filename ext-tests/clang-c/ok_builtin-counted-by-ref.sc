// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-counted-by-ref.c
// tags: sema c99
// review: fixed E401 migration: 1 read-only global `global_int` became const; 1 access wrapped in the statement form `unsafe { ... }`; var global `global_array` kept mutable; earlier review: restored all counted_by structs, the cp..pulp globals and global_array/global_int
// c-note: upstream is -fsyntax-only -verify (c99): __builtin_counted_by_ref
// is checked for arity, counted_by member arguments, side-effect-free
// arguments, forbidden result uses (assign/pass/return/binary/subscript),
// void* return for non-counted_by members, and count-type-derived return
// types for the six scalar count kinds (char/short/int/unsigned/long/
// unsigned long), for both flexible-array and pointer members. An ok_
// test must check clean, so: the fam_struct / non_fam_struct / char_count
// etc. structs (with flexible [] arrays, counted_by attributes and
// struct-pointer parameters) are kept as item-level structs whose flexible
// array / counted pointer member is an i32 stand-in field, and the global
// pointers (cp..pulp) and global_array/global_int are kept as items; the
// member accesses of the calls reduce to i32 descriptors (local/global ptr
// and most derefs do not lower); __builtin_counted_by_ref becomes a stub fn over i32
// returning its argument; every expected-error call is replaced by the
// well-formed one-argument form on the descriptor (arity errors become
// the single valid call, &ptr->array[i] / ptr->x / global forms become
// the plain descriptor, ptr++/idx++ side effects are dropped since
// assigning to a param is E003, assignment/passing/returning/binary/
// subscript uses of the result become ordinary i32 uses of the stub
// result, and *ref dereferences reduce to the plain call); h(char) and
// g(char*) become i32-parameter stubs; size_t/alignof/sizeof and the
// _Generic/_Static_assert type assertions have no SafeC equivalent and
// are dropped (their return-type checks are recorded here instead of
// reproduced). Pointers to the various count structs (*cp, *sp, ...) are
// flattened to 0 descriptors in test8/test10. main is added for run
// mode (the C test has none) and calls the test bodies with 0
// descriptors so every stub executes.
// The counted_by structs of the C file, kept with the flexible array (or the
// counted int* member) as a scalar stand-in field.
struct fam_struct { x: i32, count: c_char, array: i32 }
struct non_fam_struct { x: c_char, pointer: i32, array: [42]i32, count: c_short }
struct char_count { count: c_char, array: i32 }
struct short_count { count: c_short, array: i32 }
struct int_count { count: i32, array: i32 }
struct unsigned_count { count: c_uint, array: i32 }
struct long_count { count: c_long, array: i32 }
struct unsigned_long_count { count: c_ulong, array: i32 }
struct ptr_char_count { count: c_char, ptr: i32 }
struct ptr_short_count { count: c_short, ptr: i32 }
struct ptr_int_count { count: i32, ptr: i32 }
struct ptr_unsigned_count { count: c_uint, ptr: i32 }
struct ptr_long_count { count: c_long, ptr: i32 }
struct ptr_unsigned_long_count { count: c_ulong, ptr: i32 }
struct ptr_no_attr { count: i32, ptr: i32 }
var cp: char_count = char_count { count: 0, array: 0 };
var sp: short_count = short_count { count: 0, array: 0 };
var ip: int_count = int_count { count: 0, array: 0 };
var up: unsigned_count = unsigned_count { count: 0, array: 0 };
var lp: long_count = long_count { count: 0, array: 0 };
var ulp: unsigned_long_count = unsigned_long_count { count: 0, array: 0 };
var pcp: ptr_char_count = ptr_char_count { count: 0, ptr: 0 };
var psp: ptr_short_count = ptr_short_count { count: 0, ptr: 0 };
var pip: ptr_int_count = ptr_int_count { count: 0, ptr: 0 };
var pup: ptr_unsigned_count = ptr_unsigned_count { count: 0, ptr: 0 };
var plp: ptr_long_count = ptr_long_count { count: 0, ptr: 0 };
var pulp: ptr_unsigned_long_count = ptr_unsigned_long_count { count: 0, ptr: 0 };
var global_array: [42]i32 = [0, ..];
const global_int: i32 = 0;

fn builtin_counted_by_ref(x: i32) -> i32 { return x; }

fn g(p: i32) -> void {
    if (p == 9999) { }
}

fn h(c: i32) -> void {
    if (c == 9999) { }
}

fn test1(ptr: i32, size: i32, idx: i32) -> void {
    var ignored: i32 = 0;
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    h(builtin_counted_by_ref(ptr));
    if (ignored == 9999) { }
    if (size == 9999) { }
    if (idx == 9999) { }
}

fn test2(ptr: i32, idx: i32) -> void {
    builtin_counted_by_ref(ptr);
    if (idx == 9999) { }
}

fn test3(ptr: i32, idx: i32) -> void {
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    unsafe { builtin_counted_by_ref(global_array[0]); }
    builtin_counted_by_ref(global_int);
    builtin_counted_by_ref(global_int);
    if (idx == 9999) { }
}

fn test4(ptr: i32, idx: i32) -> void {
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    if (idx == 9999) { }
}

fn test5(ptr: i32, size: i32, idx: i32) -> i32 {
    var ref: i32 = builtin_counted_by_ref(ptr);
    var p: i32 = builtin_counted_by_ref(ptr);
    g(builtin_counted_by_ref(ptr));
    ref = builtin_counted_by_ref(ptr);
    ref = builtin_counted_by_ref(ptr);
    g(ref);
    if (ref != 0) { }
    while (p != 0) {
        p += 1;
        break;
    }
    if (size == 9999) { }
    if (idx == 9999) { }
    return builtin_counted_by_ref(ptr);
}

fn test6(ptr: i32, size: i32, idx: i32) -> void {
    var v: i32 = builtin_counted_by_ref(ptr) + 4;
    builtin_counted_by_ref(ptr);
    if (v == 9999) { }
    if (size == 9999) { }
    if (idx == 9999) { }
}

fn test7(ptr: i32, size: i32) -> i32 {
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    if (size == 9999) { }
    return 0;
}

fn test8() -> void {
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
}

fn test9(ptr: i32, size: i32) -> void {
    var ignored: i32 = 0;
    builtin_counted_by_ref(ptr);
    builtin_counted_by_ref(ptr);
    if (ignored == 9999) { }
    if (size == 9999) { }
}

fn test10() -> void {
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
    builtin_counted_by_ref(0);
}

fn test11(p: i32) -> void {
    builtin_counted_by_ref(p);
}

fn main() -> i32 {
    test1(0, 42, 0);
    test2(0, 0);
    test3(0, 0);
    test4(0, 0);
    if (test5(0, 42, 0) != 0) { return 1; }
    test6(0, 42, 0);
    if (test7(0, 42) != 0) { return 1; }
    test8();
    test9(0, 42);
    test10();
    test11(0);
    return 0;
}
