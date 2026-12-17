// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921006-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strcmp is incidental here and is rewritten as the
// c-note: library strcmp it expands to.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn main() -> i32 {
    var r: c_int = strcmp("X", "");
    if (r < 0) { abort(); }
    exit(0);
    return 0;
}
