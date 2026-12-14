// source: refs/rust/src/llvm-project/clang/test/Parser/MicrosoftExtensions.c
// tags: parser ms-extensions
// review: fixed read-only global e became const, so main needs no unsafe (E401)
// c-note: the Microsoft-only syntax (__declspec, calling conventions, __w64,
// __ptr32/__ptr64/__sptr/__uptr, the #@ charify macro, MS attribute lists,
// __noop/__assume/__debugbreak) has no SafeC counterpart; it is dropped and the
// declarations underneath are kept. Every pointer is lowered to an integer
// type: ptr parameters lower, but a local or global ptr is still E600-slice,
// and passing null to a ptr parameter aborts the emitter ("reachable
// expression kind 6 has no type"). The unsigned __int64 casts are the same
// integer casts. The align_before_key tests assert alignment, which SafeC has
// no static_assert for, so the structs are only declared. Empty structs get a
// dummy field because an empty struct emits a failing layout assertion. main is added for the
// run-mode area. `char x = FOO(a)` (the #@ charify extension) is the one
// character 'a', written as its code 97 because `x as c_char` emits an
// undefined cast helper.
fn func0() -> i32 {
    return 0;
}

fn func() -> i32 {
    return 0;
}

var tptr: () -> i32 = func;

fn fastpfunc_target() -> void {}

var fastpfunc: () -> void = fastpfunc_target;

fn VarR4FromDec() -> void {}

fn ltoa(val: c_long, dst: i32, radix: i32) -> i32 {
    return dst;
}

fn xxx(memory: i32) -> i32 {
    return memory;
}

type ULONG_PTR = c_ulong;
type PULONG_PTR = c_ulong;

fn PtrToPtr64(p: c_ulonglong) -> c_ulonglong {
    return p;
}

fn PtrToPtr32(p: c_uint) -> c_uint {
    return p;
}

fn pr8264() -> void {}
fn pr8264_1() -> void {}
fn pr8264_2() -> void {}
fn pr8264_3() -> void {}
fn pr8264_4() -> void {}

fn foo99() -> i32 {
    return 99;
}

fn test_ms_alignof_alias() -> void {
    var s: c_uint = 4;
    s = 4;
}

var x: c_char = 97;

enum E { e1 }

enum E2 { i, j, k }

enum E3 { a, b, c }

const e: E3 = E3.a;

fn deprecated_enum_test() -> void {
    var e1: E2 = E2.i;
    var e2: E3 = E3.b;
    var e3: E3 = e;
}

fn foo1(param: i32) -> i32 {
    return param;
}

fn f() -> void {}

fn ms_intrinsics(a: i32) -> void {}

struct S1 {
    dummy: i32,
}

struct S2 {
    dummy: i32,
}

struct S3 {
    dummy: i32,
}

fn dep_func_test() -> void {}
fn dep_func_test2() -> void {}
fn dep_func_test3() -> void {}

struct S4 {
    dummy: i32,
}

struct S5 {
    dummy: i32,
}

struct S6 {
    dummy: i32,
}

var psp: i32 = 0;
var pup: i32 = 0;
var psp32: i32 = 0;
var pup32: i32 = 0;
var psp64: i32 = 0;
var pup64: i32 = 0;
var ppsp32: i32 = 0;

type ignored_quals_dummy1 = i32;
type ignored_quals1 = i32;
type ignored_quals_dummy2 = () -> void;
type ignored_quals2 = () -> void;
type ignored_quals_dummy3 = () -> void;
type ignored_quals3 = () -> void;
type ignored_quals_dummy4 = () -> void;
type ignored_quals4 = () -> void;
type ignored_quals_dummy5 = () -> void;
type ignored_quals5 = () -> void;
type ignored_quals_dummy6 = () -> void;
type ignored_quals6 = () -> void;

struct align_before_key1 {
    dummy: i32,
}

struct align_before_key2 {
    dummy: i32,
}

struct align_before_key3 {
    dummy: i32,
}

fn PR28782(i: i32) -> void {
    var n: i32 = 0;
    match (i) {
        0 => {
            var m: i32 = 0;
            m += 1;
            n = m;
        }
        default => {}
    }
    n += 1;
}

fn main() -> i32 {
    return foo99() - 99;
}
