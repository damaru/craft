// source: refs/rust/src/llvm-project/clang/test/Parser/types.c
// tags: parser
// review: fixed added the missing `main` (the file did not link); the E400 pointer store is a statement-form `unsafe { ... }` block
// c-note: expected-no-diagnostics upstream. The C file only exercises name
// lookup: a member named X may shadow a typedef X, and a variable named foo
// may shadow struct tag foo. In SafeC a struct field and a type alias live in
// different namespaces by construction, and struct foo itself is the type
// name, so the file reduces to declaring both shapes and touching the fields.
// The `foo->x = 0` store goes through a local pointer inside the statement
// form `unsafe { ... }` (E400); main was added (upstream has none) and calls
// both probes.
struct Y { X: c_short }
struct foo { x: i32 }

fn probe_y() -> c_short {
    var y: Y = Y { X: 1 };
    return y.X;
}

fn probe_foo() -> i32 {
    var f: foo = foo { x: 0 };
    var p: ptr foo = (&f) as ptr foo;
    unsafe { (*p).x = 0; }
    return f.x;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if ((probe_y() as i32) != 1) { bad += 1; }
    if (probe_foo() != 0) { bad += 1; }
    return bad;
}
