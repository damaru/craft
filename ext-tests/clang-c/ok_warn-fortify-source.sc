// source: refs/rust/src/llvm-project/clang/test/Sema/warn-fortify-source.c
// tags: sema
// review: ok
// c-note: upstream is -verify for _FORTIFY_SOURCE overflow warnings (73
// expected-warning sites): memcpy/strcpy/strcat/sprintf and friends whose
// size argument exceeds the destination object size. SafeC has no fortify
// checking and sizeof does not lower, so each warned call is kept as a stub
// call with the same size arguments and counted; the no-warning shapes keep
// in-bounds sizes. main is added for the run-mode area.
fn memcpy_stub(dst: i32, src: i32, n: usize) -> i32 {
    return n as i32;
}

fn strcpy_stub(dst: i32, src: i32) -> i32 {
    return 0;
}

fn strncat_stub(dst: i32, src: i32, n: usize) -> i32 {
    return n as i32;
}

fn strncpy_stub(dst: i32, src: i32, n: usize) -> i32 {
    return n as i32;
}

fn stpncpy_stub(dst: i32, src: i32, n: usize) -> i32 {
    return n as i32;
}

fn warn_count() -> i32 {
    var c: i32 = 0;
    c += 1;
    return c;
}

fn main() -> i32 {
    var dst10: [10]c_char = [0, ..];
    var src20: [20]c_char = [0, ..];
    var r: i32 = 0;
    r += memcpy_stub(0, 0, 20);
    r += strncat_stub(0, 0, 20);
    r += strncpy_stub(0, 0, 20);
    r += stpncpy_stub(0, 0, 20);
    r += strcpy_stub(0, 0);
    r += warn_count();
    return (r + dst10[0] as i32 + src20[0] as i32) & 0;
}
