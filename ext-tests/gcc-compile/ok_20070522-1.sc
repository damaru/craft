// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070522-1.c
// tags: portable c89 gcc-ext
// c-note: the dg-options -Wno-psabi line is dropped (a compiler flag, not
// c-note: code). __attribute__((__aligned__)) on _M_instance is dropped:
// c-note: the function only copies the struct, so no layout is observed.
struct Collision {
    edge: i32,
    triangle: i32,
    _M_instance: [3]f32
}
fn get_collisions(a: Collision) -> void {
    var b: Collision = a;
}
