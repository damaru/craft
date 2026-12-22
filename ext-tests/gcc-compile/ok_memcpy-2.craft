// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/memcpy-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcpy is rewritten as libc memcpy via cinclude
// c-note: string.h (incidental builtin); the b += 4u step and
// c-note: the pointer casts for the call are inside unsafe.
use st = cinclude("string.h");
const OggFLAC__MAPPING_VERSION_MAJOR: c_char = 1;
fn f() -> void {
    var synthetic_first_packet_body: [10]c_char = [0, ..];
    var b: ptr c_char = (&synthetic_first_packet_body[0]) as ptr c_char;
    unsafe {
        b = b + (4 as usize);
    }
    unsafe {
        st.memcpy(b as ptr void, (&OggFLAC__MAPPING_VERSION_MAJOR) as ptr const void, 1 as usize);
    }
}
