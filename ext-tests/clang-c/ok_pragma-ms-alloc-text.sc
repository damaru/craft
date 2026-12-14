// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-ms-alloc-text.c
// tags: sema ms-extensions
// review: fixed E401: the written global `foo2` stays `var`, its write and read are statement-form `unsafe`
// c-note: upstream is -verify -fms-extensions syntax-only: `#pragma
// alloc_text("hello", foo)` and the static foo1 are no-error, while the same
// pragma naming the variable foo2 is expected-error ('#pragma alloc_text' is
// applicable only to functions). SafeC has no preprocessor pragmas, so the
// pragmas are dropped and foo/foo1 keep their definitions. The offending
// variable case cannot stay in a well-formed ok_ file, so it is kept in shape
// as a plain file-scope i32 var `foo2` with the pragma omitted (documented
// here). The C `void foo();` forward declarations become the definitions
// themselves (foo2 has no declared type distinction). main is added for run
// mode (upstream is -fsyntax-only): it calls foo/foo1 and sets foo2, which
// stays a `var` global, so its write and read are statement-form `unsafe`
// (ISS-173).
var foo2: i32 = 0;

fn foo() -> void {
}

fn foo1() -> void {
}

fn main() -> i32 {
    var bad: i32 = 0;
    foo();
    foo1();
    unsafe { foo2 = 7; }
    unsafe { if (foo2 != 7) { bad += 1; } }
    return bad;
}
