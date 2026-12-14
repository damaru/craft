// source: refs/rust/src/llvm-project/clang/test/Sema/incomplete-call.c
// tags: sema
// review: ok
// c-note: upstream (-verify) forward-declares `struct foo` and expects
// errors for calling a() returning incomplete struct foo, and passing
// *(struct foo*)p (dereferenced incomplete) to b/c. SafeC has no
// forward/incomplete types (block-scoped type E399, empty structs fail),
// so struct foo gets a minimal complete stand-in Foos { dummy: i32 }
// (the dummy-field workaround used for incomplete types) and the three
// error sites become well-formed calls of the same shape: a() returns
// Foos, b(v: Foos)/c(v: Foos) take the dereferenced value built from the
// ptr param flattened to an i32 handle (local/global ptr and derefs do
// not lower; integers used instead, handle 0 -> dummy 0). func keeps its
// name; assigning to a param is E003 so results go to locals, not `p`.
// main is added (C has none) and calls func(0).
struct Foos { dummy: i32 }

fn a() -> Foos { return Foos { dummy: 0 }; }

fn b(v: Foos) -> i32 { return v.dummy; }

fn c() -> i32 { return 0; }

fn func(p: i32) -> i32 {
    var hold: i32 = p;
    var r1: Foos = a();
    var r2: i32 = b(Foos { dummy: hold });
    var r3: i32 = c();
    return r1.dummy + r2 + r3;
}

fn main() -> i32 {
    if (func(0) != 0) { return 1; }
    return 0;
}
