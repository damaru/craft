// source: refs/rust/src/llvm-project/clang/test/Sema/fn-ptr-as-fn-prototype.c
// tags: sema
// review: fixed E401: the `gp` global stays `var` (a const fn pointer is E511) and its call is wrapped in a statement-form unsafe block
// c-note: upstream is an -ast-print FileCheck: it asserts only that the
// typedef void (*g)(); prints before the global enum and that f follows,
// i.e. ActOnEndFunctionDeclarator runs after the typedef so the enum is
// at global scope. SafeC has no AST print, so the items are kept in
// order: g is a function-pointer type alias (void (*g)() with no params
// becomes (i32) -> void since a bare void parameter list is not
// expressible; the alias is only declared, as in C), the anonymous enum
// with k = -1 becomes a named enum E with member k (explicit enum
// discriminants are dropped by the emitter, so k is the first implicit
// member), gp is a var of type g initialised with a stub fn, and f keeps
// its empty body. main is added (upstream has none) and calls f and gp.
type g = (i32) -> void;

enum E { k }

fn stub_g(x: i32) -> void { if (x != 0) { } }

var gp: g = stub_g;

fn f() -> void { }

fn main() -> i32 {
    f();
    // gp stays `var` (a const fn pointer is E511), so the call is unsafe.
    unsafe { gp(0); }
    return 0;
}
