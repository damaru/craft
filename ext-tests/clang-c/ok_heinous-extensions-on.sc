// source: refs/rust/src/llvm-project/clang/test/Sema/heinous-extensions-on.c
// tags: sema
// review: ok
// c-note: upstream (-verify -Wno-error=invalid-gnu-asm-cast) expects two
// warnings for casts used as lvalues in inline asm: asm("nop" : : "m"((int)(a)))
// (PR3788) and asm("nop" : "=r"((unsigned)a)) (PR3794). SafeC has no inline
// asm and no cast-to-lvalue, so the asm lines cannot be spelled; instead foo
// keeps the two cast expressions on the local `a` as plain assignments to a
// sink (the well-formed shape the warning was about), dropping the asm
// constraint strings. main is added (the C test has none) and calls foo.
fn foo() -> i32 {
    var a: i32 = 3;
    var sink: i32 = a as i32;
    sink = a as c_uint as i32;
    return sink;
}

fn main() -> i32 {
    var r: i32 = foo();
    if (r != 3) { return 1; }
    return 0;
}
