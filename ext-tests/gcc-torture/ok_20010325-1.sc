// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010325-1.c
// tags: portable c89 needs-libc
// c-note: wide string/char literals have no SafeC spelling; L"a" "b"[1]
// c-note: is translated as indexing the concatenated narrow string "ab" at 1
// c-note: and comparing with the byte value of L'b'.
extern "C" {
    fn exit(status: c_int) -> void;
    fn abort() -> void;
}

fn main() -> i32 {
    const w: str = "ab";
    if w[1] != ('b' as u8) {
        abort();
    }
    exit(0);
    return 0;
}
