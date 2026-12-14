// source: refs/rust/src/llvm-project/clang/test/Parser/gcc-for-loop-init-compatibility.c
// tags: parser c89 c99
// review: ok
// c-note: upstream is -verify only: a decl in a for-loop init warns under
// c89/gnu89 and is clean under c99 (selected by -DC99, branches resolved by
// hand). SafeC for(;;) takes the declaration directly, so foo keeps the
// literal loop, counting iterations in an i32; empty body kept as a block.
// main added (upstream has none), calls foo and returns 0.
fn foo() -> void {
    var n: i32 = 0;
    for (var i: i32 = 0; i < 10; i += 1) {
        n += 1;
    }
    if (n == 99) { n += 1; }
}

fn main() -> i32 {
    foo();
    return 0;
}
