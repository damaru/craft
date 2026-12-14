// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-stackaddress.c
// tags: sema
// review: ok
// c-note: upstream -verify expects errors for every malformed call: a
// non-constant level, levels -1/0xFFFFF outside [0,65535], and an argument
// to __builtin_stack_address. An ok_ test must check clean, so only the
// well-formed level-0 calls a(), c(), e(), g(), h() are kept, with the
// void* result replaced by a fixed i32 stand-in (SafeC has no
// return/frame/stack-address builtins and ptr locals do not lower). The
// error functions b, d, f and i are dropped: their only content is the
// diagnostic, and i() also shows the builtin takes no argument at all.
// main is added for run mode; the C test has none.
fn a(x: c_uint) -> i32 {
    var aret: i32 = 0;
    if (x == 0) {
        aret = 4096;
    }
    return aret;
}

fn c(x: c_uint) -> i32 {
    var cret: i32 = 0;
    if (x == 0) {
        cret = 4096;
    }
    return cret;
}

fn e(x: c_uint) -> i32 {
    var eret: i32 = 0;
    if (x == 0) {
        eret = 4096;
    }
    return eret;
}

fn g(x: c_uint) -> i32 {
    var gret: i32 = 0;
    if (x == 0) {
        gret = 4096;
    }
    return gret;
}

fn h(x: c_uint) -> i32 {
    var hret: i32 = 0;
    if (x == 0) {
        hret = 4096;
    }
    return hret;
}

fn main() -> i32 {
    if (a(0) != 4096) { return 1; }
    if (c(0) != 4096) { return 2; }
    if (e(0) != 4096) { return 3; }
    if (g(0) != 4096) { return 4; }
    if (h(0) != 4096) { return 5; }
    return 0;
}
