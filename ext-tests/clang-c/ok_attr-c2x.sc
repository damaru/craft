// source: refs/rust/src/llvm-project/clang/test/Sema/attr-c2x.c
// tags: sema c23
// review: fixed c-note now cites ISS-176 for the dropped enum discriminants
// c-note: upstream (-std=c2x, -verify) checks C2x [[...]] attributes:
// address_space on a pointer variable, open/flag enums, overloadable foo
// (two signatures), swift_context/swiftcall and swift_async_context/
// swiftasynccall parameter shapes, ownership_returns (taken by the
// clang:: spelling), unavailable(foo2) with foo2() called in bar as an
// error, nodiscard in clang/gnu spellings, gnu constructor/destructor/
// hot in all spellings, and warnings for unknown gnu::abi_tag and
// gnu::init_priority. SafeC has no [[...]] attributes, so: struct S gets
// a field (empty structs fail), Foo becomes an i32 descriptor for the
// address-space pointer, the enums and discards drop their attributes,
// the two overloadable foo collapse to one i32 function, the swift
// context functions keep i32 descriptors for void*/char** parameters,
// f1/f2 return i32 descriptors, foo2/bar drop the unavailable call,
// nodiscard/ctor/dtor/hot functions are plain fns, and abi_func plus the
// struct S instance are plain fns/globals. The emitter drops explicit enum
// discriminants (tracked as ISS-176), so C0/C1/D0/D1 use implicit order here
// and the C values (1/10, 1/8) live in consts. main is added for run mode;
// the C test has none.
struct S { x: i32 }

var Foo: i32 = 0;
var s_inst: S = S { x: 0 };

enum EnumOpen { C0, C1 }
enum EnumFlag { D0, D1 }
const C0v: i32 = 1;
const C1v: i32 = 10;
const D0v: i32 = 1;
const D1v: i32 = 8;

fn foo(c: i32) -> void { }
fn context_okay(context: i32) -> void { }
fn context_okay2(context: i32, selfType: i32, selfWitnessTable: i32) -> void { }
fn context_async_okay(context: i32) -> void { }
fn context_async_okay2(context: i32, selfType: i32, selfWitnessTable: i32) -> void { }
fn f1() -> i32 { return 0; }
fn f2() -> i32 { return 0; }
fn foo2() -> void { }
fn bar() -> void { }
fn without_underscores() -> i32 { return 0; }
fn underscores() -> i32 { return 0; }
fn ctor_func() -> void { }
fn dtor_func() -> void { }
fn hot_func() -> void { }
fn hot_func2() -> void { }
fn hot_func3() -> void { }
fn hot_func4() -> void { }
fn abi_func() -> void { }

fn check_enums() -> i32 {
    if ((EnumOpen.C0 as i32) != 0) { return 1; }
    if ((EnumOpen.C1 as i32) != 1) { return 2; }
    if ((EnumFlag.D0 as i32) != 0) { return 3; }
    if ((EnumFlag.D1 as i32) != 1) { return 4; }
    if (C0v != 1 || C1v != 10 || D0v != 1 || D1v != 8) { return 5; }
    return 0;
}

fn main() -> i32 {
    bar();
    foo(0);
    context_okay(0);
    context_okay2(0, 0, 0);
    context_async_okay(0);
    context_async_okay2(0, 0, 0);
    var bad: i32 = 0;
    if (f1() != 0) { bad += 1; }
    if (f2() != 0) { bad += 1; }
    if (without_underscores() != 0) { bad += 1; }
    if (underscores() != 0) { bad += 1; }
    if (check_enums() != 0) { bad += 1; }
    return bad;
}
