// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080222-1.c
// tags: portable c89 needs-libc
// c-note: the flexible data[1] member is sized [5]c_uchar (the furthest
// c-note: index the test reaches) because SafeC has no flexible array
// c-note: members; the cast of space to a container pointer and the
// c-note: field read are inside unsafe; the global space is renamed
// c-note: spc because space is a reserved SafeC identifier.
struct Container {
    data: [5]c_uchar,
}
var spc: [6]c_uchar = [1 as c_uchar, 2 as c_uchar, 3 as c_uchar, 4 as c_uchar, 5 as c_uchar, 6 as c_uchar];
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr Container) -> i32 {
    unsafe {
        return (*p).data[4] as i32;
    }
}
fn main() -> i32 {
    var r: i32 = 0;
    unsafe {
        r = foo((&spc[0]) as ptr Container);
        if (r != 5) {
            abort();
        }
    }
    return 0;
}
