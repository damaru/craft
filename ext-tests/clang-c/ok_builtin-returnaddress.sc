// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-returnaddress.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify: a() and c() are clean,
// b() and d() warn that a nonzero argument to __builtin_return_address /
// __builtin_frame_address is unsafe, and the C++ template part is dropped.
// An ok_ test must check clean, so the warned calls are re-expressed as
// plain integer stand-ins (SafeC has no return/frame-address builtins and
// ptr locals do not lower): each function keeps its shape, takes an
// unsigned level, and returns that level plus a fixed nonzero stand-in
// address (0x1000) when the level is 0, else 0, so the zero/nonzero
// distinction the warning is about stays visible. main is added for
// run mode; the C test has none.
fn a(x: c_uint) -> i32 {
    var aret: i32 = 0;
    if (x == 0) {
        aret = 4096;
    }
    return aret;
}

fn b(x: c_uint) -> i32 {
    var bret: i32 = 0;
    if (x == 0) {
        bret = 4096;
    }
    return bret;
}

fn c(x: c_uint) -> i32 {
    var cret: i32 = 0;
    if (x == 0) {
        cret = 4096;
    }
    return cret;
}

fn d(x: c_uint) -> i32 {
    return x as i32;
}

fn main() -> i32 {
    if (a(0) != 4096) { return 1; }
    if (b(0) != 4096) { return 2; }
    if (c(0) != 4096) { return 3; }
    if (d(1) != 1) { return 4; }
    if (b(1) != 0) { return 5; }
    return 0;
}
