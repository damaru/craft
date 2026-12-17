// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920415-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the __label__/&&l computed goto through a nested function is
// c-note: replaced by a direct goto l in unsafe (the label is reached
// c-note: unconditionally, skipping abort); implicit-int main is
// c-note: normalized; implicitly declared exit becomes an extern.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    unsafe {
        goto l;
    }
    abort();
    return 0;
l:
    exit(0);
    return 0;
}
