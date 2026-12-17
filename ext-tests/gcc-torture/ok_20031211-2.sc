// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031211-2.c
// tags: portable c89 needs-libc
// c-note: the 3-bit bit-field becomes a plain c_uint field; assigning
// c-note: 131 masks to 3, as C truncation does; foo (implicitly declared
// c-note: in C after main) is defined before main here; -fpermissive is
// c-note: a harness flag with no SafeC equivalent and is dropped.
struct a { bitfield: c_uint }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(z: c_uint) -> void {
    if (z != (3 as c_uint)) {
        abort();
    }
}
fn main() -> i32 {
    var av: a = a { bitfield: 0 as c_uint };
    av.bitfield = (131 as c_uint) & (7 as c_uint);
    foo(av.bitfield);
    exit(0);
    return 0;
}
