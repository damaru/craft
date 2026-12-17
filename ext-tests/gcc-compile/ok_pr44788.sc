// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44788.c
// tags: portable c89
// c-note: the forward declaration of foo becomes an extern block
// c-note: definition-first shape. decode_buffer[t] and the store
// c-note: through mlt_buffer1 are sequenced inside unsafe; i is
// c-note: converted to float explicitly.
extern "C" {
    fn foo(p: ptr f32) -> void;
}
fn joint_decode(mlt_buffer1: ptr f32, t: i32) -> void {
    var decode_buffer: [1060]f32 = [0.0, ..];
    foo((&decode_buffer[0 as usize]) as ptr f32);
    for (var i: i32 = 0; i < 10; i += 1) {
        var dv: f32 = decode_buffer[t as usize];
        unsafe {
            mlt_buffer1[i as usize] = (i as f32) * dv;
        }
    }
}
