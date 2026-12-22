// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990211-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #define N becomes a const i32.
const N: i32 = 77;
extern "C" {
    fn abort() -> void;
}
fn func(i: i32) -> void {
    if ((i < 0) && (i >= 0)) {
        abort();
    }
    if ((i > 0) && (i <= 0)) {
        abort();
    }
    if ((i >= 0) && (i < 0)) {
        abort();
    }
    if ((i <= 0) && (i > 0)) {
        abort();
    }
    if ((i < N) && (i >= N)) {
        abort();
    }
    if ((i > N) && (i <= N)) {
        abort();
    }
    if ((i >= N) && (i < N)) {
        abort();
    }
    if ((i <= N) && (i > N)) {
        abort();
    }
    if (!((i < 0) || (i >= 0))) {
        abort();
    }
    if (!((i > 0) || (i <= 0))) {
        abort();
    }
    if (!((i >= 0) || (i < 0))) {
        abort();
    }
    if (!((i <= 0) || (i > 0))) {
        abort();
    }
    if (!((i < N) || (i >= N))) {
        abort();
    }
    if (!((i > N) || (i <= N))) {
        abort();
    }
    if (!((i >= N) || (i < N))) {
        abort();
    }
    if (!((i <= N) || (i > N))) {
        abort();
    }
    return;
}
fn main() -> i32 {
    func(0);
    func(1);
    return 0;
}
