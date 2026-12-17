// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr29156.c
// tags: portable c89 needs-libc
// c-note: struct types test1/test2 are kept (only the bare name test
// c-note: is reserved). The global named global is renamed glob.
// c-note: Field accesses through the pointer parameters go through
// c-note: local pointer copies inside one unsafe block.
extern "C" {
    fn abort() -> void;
}
struct test1 { a: i32, b: i32 }
struct test2 { d: f32, sub: test1 }
var glob: i32 = 0;
fn bla(xa: ptr test1, xb: ptr test2) -> i32 {
    var xa2: ptr test1 = xa;
    var xb2: ptr test2 = xb;
    unsafe {
        glob = 1;
        (*xb2).sub.a = 1;
        (*xa2).a = 8;
        return (*xb2).sub.a;
    }
}
fn main() -> i32 {
    var pom: test2 = test2 { d: 0.0, sub: test1 { a: 0, b: 0 } };
    if (bla((&pom.sub) as ptr test1, (&pom) as ptr test2) != 8) {
        abort();
    }
    return 0;
}
