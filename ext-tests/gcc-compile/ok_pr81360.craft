// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr81360.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: The dg -fpermissive option is dropped. typedef a;, f and g
// c-note: are implicit-int typedefs and map to i32. The implicitly
// c-note: declared e is an extern C declaration; __PRETTY_FUNCTION__
// c-note: in b is the string "b". The __attribute__((optimize(0)))
// c-note: on h is dropped. The uninitialised i is zero-initialised
// c-note: and spelled as a null ptr void via a usize cast inside
// c-note: unsafe. sizeof(f) is sizeof of the type alias f.
type a = i32;
type f = i32;
type g = i32;
extern "C" {
    fn e(x: i32, s: ptr const c_char) -> i32;
}
fn b(c: ptr void, d: a) -> void {
    if (c != null) {
        e(0, "b");
    }
}
fn h() -> void {
    var i: g = 0;
    var p: ptr void = null;
    unsafe {
        p = (((i as usize)) as ptr void);
    }
    b(p, ((sizeof(f)) as i32));
}
