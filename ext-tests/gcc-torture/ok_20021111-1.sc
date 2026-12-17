// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021111-1.c
// tags: portable c89 needs-libc
// c-note: static local i lifted to an item-level var; C parameter type
// c-note: renamed typ; global reads/writes are inside unsafe.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
var i: i32 = 0;
fn aim_callhandler(sess: i32, conn: i32, family: c_ushort, typ: c_ushort) -> i32 {
    if (conn == 0) {
        return 0;
    }
    if (typ == (0xffff as c_ushort)) {
        return 0;
    }
    unsafe {
        if (i >= 1) {
            abort();
        }
        i += 1;
    }
    return aim_callhandler(sess, conn, family, 0xffff as c_ushort);
}
fn main() -> i32 {
    aim_callhandler(0, 1, 0, 0);
    exit(0);
    return 0;
}
