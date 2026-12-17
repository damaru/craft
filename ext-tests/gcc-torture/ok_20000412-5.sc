// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000412-5.c
// tags: portable c89 needs-libc
// c-note: anonymous struct named Lastglob; its field type is renamed typ
// c-note: (type is a SafeC keyword); lastglob[1] becomes [1]Lastglob
// c-note: initialized with a struct literal.
struct Lastglob { node: i32, typ: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var lastglob: [1]Lastglob = [Lastglob { node: 0, typ: 1 }];
    if (lastglob[0].node != 0 || lastglob[0].typ != 1) {
        abort();
    }
    exit(0);
    return 0;
}
