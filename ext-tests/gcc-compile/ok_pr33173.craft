// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33173.c
// tags: portable c99 needs-cpp needs-libc gcc-ext
// c-note: __SIZE_TYPE__ size_t becomes usize. The __extension__
// c-note: statement-expression implementing __builtin_strcmp (with
// c-note: __builtin_constant_p and strlen length probes) is concretised
// c-note: to a plain strcmp call; the C condition is !strcmp(v1, v2), so
// c-note: the dot is printed on equality. __builtin_printf becomes printf
// c-note: via cinclude. ver1 is zero-initialised (uninitialised in C).
use stdiom = cinclude("stdio.h");
use strm = cinclude("string.h");
struct _G_fpos_t { }
struct rend_service_descriptor_s { patchlevel: i32, status_tag: [32]c_char }
type tor_version_t = rend_service_descriptor_s;
fn test_dir_format() -> void {
    var ver1: tor_version_t = rend_service_descriptor_s { patchlevel: 0, status_tag: [0, ..] };
    unsafe {
        var v2len: c_long = ver1.patchlevel as c_long;
    }
    var v1arr: [1]c_char = [0];
    var dotarr: [2]c_char = ['.' as c_char, 0];
    var v1: ptr const c_char = (&v1arr[0]) as ptr const c_char;
    var v2: ptr const c_char = (&ver1.status_tag[0]) as ptr const c_char;
    var eq: bool = false;
    unsafe {
        eq = (strm.strcmp(v1, v2) == 0);
    }
    if (eq) {
        unsafe {
            stdiom.printf((&dotarr[0]) as ptr const c_char);
        }
    }
}
