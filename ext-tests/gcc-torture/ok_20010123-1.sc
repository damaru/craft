// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010123-1.c
// tags: portable c99 needs-libc
// c-note: the compound literal &(struct s){3,"hey there"} becomes a local tmp
// c-note: struct per loop iteration; string field is a str. i is declared in
// c-note: the for init. t->value becomes (*t).value inside unsafe.
struct s {
    value: i32,
    string: str,
}
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 4; i += 1) {
        var tmp: s = s { value: 3, string: "hey there" };
        var t: ptr s = null;
        unsafe {
            t = (&tmp) as ptr s;
            if ((*t).value != 3) {
                abort();
            }
            (*t).value = 4;
            if ((*t).value != 4) {
                abort();
            }
        }
    }
    exit(0);
    return 0;
}
