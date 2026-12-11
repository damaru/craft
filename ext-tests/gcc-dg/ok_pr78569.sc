// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr78569.c
// tags: portable needs-libc
// c-note: dg-do compile -Wformat-truncation; the # 6 line marker and blank-line run are resolved by hand (dropped). Adjacent string literals concatenated by hand. sizeof(tmp) becomes sizeof([128]c_char). snprintf declared extern (not in cinclude stdio). main added (compile-only file).
extern "C" {
    fn snprintf(s: ptr c_char, n: usize, fmt: ptr const c_char, ...) -> c_int;
}
fn test_fn() -> void {
    var tmp: [128]c_char = [0, ..];
    var fmt: str = "The Base Band sends this value as a response to a request for IMSI detach sent over the control channel uplink (see section 7.6.1).";
    snprintf(raw_ptr(tmp) as ptr c_char, sizeof([128]c_char), raw_ptr(fmt) as ptr const c_char);
}
fn main() -> i32 {
    return 0;
}
