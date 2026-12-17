// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921007-1.c
// tags: portable c89 needs-cpp needs-libc gcc-ext
// c-note: The user strcmp definition is dropped: #define strcmp
// c-note: renames the call site to __builtin_strcmp, i.e. the library
// c-note: strcmp declared here. The octal escape \376 (byte 254) is
// c-note: spelled \xfe because SafeC rejects \376.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn main() -> i32 {
    var r: c_int = strcmp("X", "X\xfe");
    if (r >= 0) { abort(); }
    exit(0);
    return 0;
}
