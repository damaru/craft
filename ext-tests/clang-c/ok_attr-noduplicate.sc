// source: refs/rust/src/llvm-project/clang/test/Sema/attr-noduplicate.c
// tags: sema
// review: ok
// c-note: upstream expects a warning for noduplicate on a variable and an
// error for noduplicate(2). SafeC has no attributes, so the variable `a`
// becomes a global var, t1 stays a plain fn, and t2 (the with-argument
// error case) becomes a plain fn so the shape survives. No diagnostics can
// be produced. Added main returning 0 (upstream is -fsyntax-only, no main).
var a: i32 = 0;

fn t1() -> void {
}

fn t2() -> void {
}

fn main() -> i32 {
    t1();
    t2();
    return 0;
}
