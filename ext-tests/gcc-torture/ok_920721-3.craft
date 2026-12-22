// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920721-3.c
// tags: portable c89 needs-libc
// c-note: static inline dropped. Post/pre-increment used as a value is
// c-note: sequenced explicitly.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn fu(data: c_ushort) -> i32 {
    return data as i32;
}
fn ru(var i: i32) -> void {
    var t1: i32 = fu(i as c_ushort);
    i += 1;
    if (t1 != 5) { abort(); }
    i += 1;
    var t2: i32 = fu(i as c_ushort);
    if (t2 != 7) { abort(); }
}
fn fs(data: c_short) -> i32 {
    return data as i32;
}
fn rs(var i: i32) -> void {
    var t1: i32 = fs(i as c_short);
    i += 1;
    if (t1 != 5) { abort(); }
    i += 1;
    var t2: i32 = fs(i as c_short);
    if (t2 != 7) { abort(); }
}
fn main() -> i32 {
    ru(5);
    rs(5);
    exit(0);
    return 0;
}
