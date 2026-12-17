// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/zerolen-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the mode(word) attribute has no SafeC spelling; word is a
// c-note: plain i32 alias (the host word type). The zero-length array
// c-note: member becomes [0]word. sizeof/alignof take types directly.
type word = i32;
struct foo { x: word, y: [0]word }
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    if (sizeof(word) != sizeof(foo)) {
        abort();
    }
    if (alignof(word) != alignof(foo)) {
        abort();
    }
    return 0;
}
