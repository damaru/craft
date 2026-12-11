// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr78304.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wall; <inttypes.h> PRIu32 is "u" (uint32_t is unsigned int on this target), resolved by hand so the format literal reads "size: %u\n"; the mismatched const char* argument is kept verbatim (checker does not format-check variadics). printf declared extern (not in cinclude stdio). main added (compile-only file).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn test_fn(msg: ptr const c_char) -> void {
    var f: str = "size: %u\n";
    printf(raw_ptr(f) as ptr const c_char, msg);
}
fn main() -> i32 {
    return 0;
}
