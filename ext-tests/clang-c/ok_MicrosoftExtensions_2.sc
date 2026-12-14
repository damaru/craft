// source: refs/rust/src/llvm-project/clang/test/Sema/MicrosoftExtensions.c
// tags: sema ms-extensions
// review: fixed writes to the mutable global e1 moved into a statement-form unsafe block (E401)
// c-note: upstream checks Microsoft C extensions: flexible array members,
// anonymous structs/unions, fixed-underlying-type enums, __declspec, __sptr/
// __ptr32, __unaligned and va_list. SafeC has none of these, so the file keeps
// the valid shapes and drops the extension syntax and every error case:
// - flexible array members become a single-field element (one i32 / c_long);
// - anonymous structs/unions are flattened into named fields, since SafeC has
//   no anonymous members (struct test exposes a, b, c, f);
// - fixed-underlying-type enums become ordinary enums; the enum field of X0 is
//   i32 because a struct field of enum type fails a layout assertion, and the
//   `enum : long long { SomeValue = 0x100000000 }` value does not fit an i32
//   enum, so it is a c_longlong const;
// - `__declspec(deprecated)` and `deprecated(...)` are dropped (deprecation
//   warnings are not modelled); the string form on Dfunc1 is kept as a plain fn;
// - all __sptr/__ptr32/__ptr64/__unaligned declarations and the ptr_func
//   redefinition/overload cases are error/warning expectations and are dropped;
// - the char*/short* pointer-to-integer casts become i32 masks (an `as c_char`
//   cast emits an undefined helper) and the _Bool conversion is an i32 test;
// - `sizeof(struct anon_fault)` is dropped (sizeof is an emitter gap, E600);
// - `test` is reserved, so `struct test` -> `test_struct` and the function
//   `test` -> `run_test`; the va_list machinery is dropped. main is added for
//   the run-mode area.
struct A { a: i32 }

struct PR28407 { a: i32 }

struct C {
    l: i32,
    c1: i32,
    c2: c_char,
}

struct D {
    l: i32,
    D_arr: i32,
}

struct notnested {
    bad1: c_long,
    bad2: c_long,
}

struct nested1 {
    a: c_long,
    var1: notnested,
    var2: notnested,
}

struct nested2 {
    b: c_long,
    a: c_long,
    var1: notnested,
    var2: notnested,
}

struct nested3 {
    d: c_long,
    e: c_long,
    f: c_long,
}

union nested6 {
    f: c_long,
}

struct test_struct {
    c: i32,
    b: c_long,
    a: c_long,
    var1: notnested,
    var2: notnested,
    f: c_long,
}

var PR20573: nested2 = nested2 { a: 3 };

enum E1 { SomeOtherValue }

struct X0 {
    field: i32,
}

const SomeValue: c_longlong = 0x100000000;

fn gen_char(ptr: i32) -> i32 {
    return ptr & 255;
}

fn gen_short(ptr: i32) -> i32 {
    return ptr & 65535;
}

fn use_ptr_bool(ptr: i32) -> i32 {
    if (ptr != 0) {
        return 1;
    }
    return 0;
}

enum DE1 { one, two }

var e1: DE1 = DE1.one;

struct DS1 {
    i: i32,
    f: f32,
}

fn Dfunc1() -> void {}

fn run_test() -> void {
    unsafe { e1 = DE1.two; }
    var s: DS1 = DS1 { i: 0 };
    Dfunc1();
    var no: DE1 = DE1.one;
    s.i += no as i32;
}

fn foo() -> void {
    var v: test_struct = test_struct { c: 0 };
    v.a += 1;
    v.b += 1;
    v.c += 1;
}

fn main() -> i32 {
    foo();
    run_test();
    return 0;
}
