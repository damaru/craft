// source: refs/rust/src/llvm-project/clang/test/Sema/stdcall-fastcall.c
// tags: sema i386
// review: fixed E401: the mutated globals `var1_sf`/`var2_sf` stay `var` and their writes and read moved into one statement-form `unsafe` block (ISS-173)
// c-note: upstream is -verify on i686: stdcall/fastcall attributes on
// plain int vars var1/var2 (expected-warnings: only applies to function
// types), foo3 with both stdcall+fastcall (expected-error: not
// compatible), foo4 first declared stdcall with no prototype (warning)
// then redeclared fastcall (expected-error: previously declared
// stdcall), and rdar8876096foo1..foo8 combining fastcall/stdcall/cdecl/
// regparm(2) in pairs (each expected-error: not compatible). SafeC has
// no calling-convention attributes and no __attribute__ syntax, and an
// ok_ file must be well formed, so every incompatible-pair error form
// becomes a plain well-formed stub keeping its name and signature
// (attributes dropped): var1/var2 plain i32 globals, foo3 a plain
// void fn, foo4 folded to one plain void fn (the conflicting second
// declaration dropped), rdar8876096foo1..8 plain (i32,i32)->void fns.
// main added (C has none; syntax-only upstream).
var var1_sf: i32 = 0;
var var2_sf: i32 = 0;

fn foo3_sf() -> void { }

fn foo4_sf() -> void { }

fn rdar8876096foo1_sf(i: i32, j: i32) -> void { }

fn rdar8876096foo2_sf(i: i32, j: i32) -> void { }

fn rdar8876096foo3_sf(i: i32, j: i32) -> void { }

fn rdar8876096foo4_sf(i: i32, j: i32) -> void { }

fn rdar8876096foo5_sf(i: i32, j: i32) -> void { }

fn rdar8876096foo6_sf(i: i32, j: i32) -> void { }

fn rdar8876096foo7_sf(i: i32, j: i32) -> void { }

fn rdar8876096foo8_sf(i: i32, j: i32) -> void { }

fn main() -> i32 {
    var sum: i32 = 0;
    unsafe {
        var1_sf = 1;
        var2_sf = 2;
        sum = var1_sf + var2_sf - 3;
    }
    foo3_sf();
    foo4_sf();
    rdar8876096foo2_sf(1, 2);
    rdar8876096foo8_sf(3, 4);
    return sum;
}
