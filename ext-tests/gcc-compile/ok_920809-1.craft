// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920809-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: K&R definition normalised: x and y are implicitly int.
// c-note: Implicit-int return becomes void. memcpy comes from
// c-note: cinclude string.h; the addresses are formed with &x and &y
// c-note: and cast to ptr void / ptr const void for the call.
use st = cinclude("string.h");
fn f(x: i32, y: i32) -> void {
    st.memcpy((&x) as ptr void, (&y) as ptr const void, 8192 as usize);
}
