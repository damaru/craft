// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40252.c
// tags: portable c89
// c-note: uint32_t is c_uint. The array parameter decays to
// c-note: ptr uint32_t and is indexed inside unsafe. The
// c-note: 0xffffffffL mask is built as (0 - 1) in c_uint to avoid
// c-note: a literal range error.
type uint32_t = c_uint;
fn IP(v: ptr uint32_t) -> void {
    unsafe {
        var v0: uint32_t = v[0];
        var r: uint32_t = ((v0 << 1) | ((v0 >> 31) & (1 as uint32_t)));
        var m: uint32_t = (0 as uint32_t) - (1 as uint32_t);
        v[0] = r & m;
    }
}
