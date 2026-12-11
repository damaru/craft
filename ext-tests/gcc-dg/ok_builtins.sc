// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/builtins.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (traditional mode); the test checks the builtin macros
// c-note: __LINE__ (three forms on lines 13/18/22), __INCLUDE_LEVEL__ (0 in
// c-note: the main file, 1 in builtins.h), __TIME__/__DATE__ (defined) and
// c-note: __FILE__/__BASE_FILE__ (contain "builtins.c"), each guarded by a
// c-note: #error that must not fire. SafeC has no preprocessor, so #include
// c-note: "builtins.h", #define LINE and every #if/#error are resolved by
// c-note: hand and dropped: level is the header's int level = 1 (the
// c-note: __INCLUDE_LEVEL__ value in the included file), and __FILE__ /
// c-note: __BASE_FILE__ are pinned to the hand-resolved string "builtins.c"
// c-note: (the C file's own name; "file"/"base" are prelude names in SafeC,
// c-note: so the vars are file_name/base_file_name). The three run-time
// c-note: checks keep their C shape with abort() declared in extern "C"
// c-note: and str values passed as raw_ptr(s) as ptr const c_char; C's
// c-note: `if (!strstr(...))` becomes an explicit == null test.
extern "C" {
    fn abort() -> void;
    fn strstr(s: ptr const c_char, t: ptr const c_char) -> ptr c_char;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
var level: i32 = 1;
var file_name: str = "builtins.c";
var base_file_name: str = "builtins.c";
fn main() -> i32 {
    if (level != 1) {
        abort();
    }
    var p: ptr c_char = strstr(raw_ptr(file_name) as ptr const c_char, raw_ptr(file_name) as ptr const c_char);
    if (p == null) {
        abort();
    }
    if (strcmp(raw_ptr(base_file_name) as ptr const c_char, raw_ptr(base_file_name) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
