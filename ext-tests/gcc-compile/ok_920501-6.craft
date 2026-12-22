// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-6.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised: z is implicitly int, y is float*.
// c-note: implicit-int return normalised to void (no return in C).
fn x(y: ptr f32, z: i32) -> void {
    unsafe {
        *y = z as f32;
    }
}
