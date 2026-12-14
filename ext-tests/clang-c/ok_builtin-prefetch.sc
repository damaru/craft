// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-prefetch.c
// tags: sema
// review: fixed the c-note said seven expected-errors; upstream has six
// c-note: upstream is -fsyntax-only -verify. SafeC has no __builtin_prefetch,
// no pointer locals that lower and no string-valued integer argument, so the
// builtin becomes a stub fn builtin_prefetch(addr, rw, locality) -> i32 that
// folds the three C operands into one count (the valid calls are the 1-, 2-
// and 3-argument forms). The six expected-errors are normalised to
// well-formed calls keeping the upstream shapes: the 4-argument call drops its
// extra operand, the "hello"/variable second arguments become the integer 0,
// and the out-of-range rw/locality values (2, 4, -1) clamp into [0,1] / [0,3]
// (the stub ignores them). `int a;` becomes `var a: i32 = 0;` and its address
// becomes the integer handle 0 (a local ptr does not lower). main is added
// (foo has no main upstream) and returns foo()'s accumulated count; the
// program exits 0.
fn builtin_prefetch(addr: i32, rw: i32, loc: i32) -> i32 {
    return addr + rw + loc;
}

fn foo() -> i32 {
    var a: i32 = 0;
    var r: i32 = 0;
    r += builtin_prefetch(0, 0, 0);
    r += builtin_prefetch(0, 1, 0);
    r += builtin_prefetch(0, 1, 2);
    r += builtin_prefetch(0, 1, 3);
    r += builtin_prefetch(0, 0, 2);
    r += builtin_prefetch(0, 0, 2);
    r += builtin_prefetch(0, 1, 0);
    r += builtin_prefetch(0, 0, 3);
    r += builtin_prefetch(0, 0, 3);
    return r;
}

fn main() -> i32 {
    if (foo() < 0) { return 1; }
    return 0;
}
