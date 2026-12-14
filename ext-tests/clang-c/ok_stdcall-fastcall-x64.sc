// source: refs/rust/src/llvm-project/clang/test/Sema/stdcall-fastcall-x64.c
// tags: sema x86_64
// review: fixed E401: the mutated globals `var1_x64`/`var2_x64` stay `var` and their writes and read moved into one statement-form `unsafe` block (ISS-173)
// c-note: upstream is -verify on x86_64: stdcall/fastcall attributes on
// plain int vars var1/var2 (expected-warnings: only applies to function
// types) and a matrix of declarations combining stdcall/fastcall/cdecl/
// regparm(2) (foo3, foo4 redeclared stdcall-then-fastcall,
// rdar8876096foo1..foo8) each expecting only not-supported-on-this-
// target warnings. SafeC has no calling-convention attributes and no
// __attribute__ syntax, so all attributes drop: var1/var2 become plain
// i32 globals, foo3 becomes a plain void fn, foo4's conflicting
// redeclarations fold to one plain fn (name kept with _x64 suffix
// functions below to avoid duplicate), and rdar8876096foo1..8 become
// plain fns (i32,i32)->void stubs keeping names/signatures minus the
// attributes. main added (C has none; syntax-only upstream) calling
// nothing observable and returning 0 after touching the vars.
var var1_x64: i32 = 0;
var var2_x64: i32 = 0;

fn foo3_x64() -> void { }

fn foo4_x64() -> void { }

fn rdar8876096foo1_x64(i: i32, j: i32) -> void { }

fn rdar8876096foo2_x64(i: i32, j: i32) -> void { }

fn rdar8876096foo3_x64(i: i32, j: i32) -> void { }

fn rdar8876096foo4_x64(i: i32, j: i32) -> void { }

fn rdar8876096foo5_x64(i: i32, j: i32) -> void { }

fn rdar8876096foo6_x64(i: i32, j: i32) -> void { }

fn rdar8876096foo7_x64(i: i32, j: i32) -> void { }

fn rdar8876096foo8_x64(i: i32, j: i32) -> void { }

fn main() -> i32 {
    var sum: i32 = 0;
    unsafe {
        var1_x64 = 1;
        var2_x64 = 2;
        sum = var1_x64 + var2_x64 - 3;
    }
    foo3_x64();
    foo4_x64();
    rdar8876096foo1_x64(1, 2);
    rdar8876096foo5_x64(3, 4);
    return sum;
}
