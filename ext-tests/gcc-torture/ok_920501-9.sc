// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-9.c
// tags: portable c99 needs-libc
// c-note: K&R print_longlong normalized to typed params. Large LL
// c-note: literals go through u64 locals (E313 in c_longlong literals);
// c-note: the hi/lo split is done in u64 instead of c_ulong.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn proc1() -> c_longlong { return 1; }
fn proc2() -> c_longlong { return 0x12345678; }
fn proc3() -> c_longlong {
    var v: u64 = 0xaabbccdd12345678;
    return v as c_longlong;
}
fn proc4() -> c_longlong { return 0 - 1; }
fn proc5() -> c_longlong {
    var v: u64 = 0xaabbccdd;
    return v as c_longlong;
}
fn print_longlong(x: c_longlong, buf: ptr c_char) -> void {
    var m64: u64 = 4294967295;
    var ux: u64 = x as u64;
    var hi: u64 = (ux >> 32) & m64;
    var lo: u64 = ux & m64;
    if (hi != 0) {
        var r: c_int = sprintf(buf, "%lx%08.lx", hi as c_ulong, lo as c_ulong);
    } else {
        var r: c_int = sprintf(buf, "%lx", lo as c_ulong);
    }
}
fn main() -> i32 {
    var buf: [100]c_char = [0, ..];
    var cmp: c_int = 0;
    print_longlong(proc1(), (&buf[0]) as ptr c_char);
    cmp = strcmp("1", (&buf[0]) as ptr const c_char);
    if (cmp != 0) { abort(); }
    print_longlong(proc2(), (&buf[0]) as ptr c_char);
    cmp = strcmp("12345678", (&buf[0]) as ptr const c_char);
    if (cmp != 0) { abort(); }
    print_longlong(proc3(), (&buf[0]) as ptr c_char);
    cmp = strcmp("aabbccdd12345678", (&buf[0]) as ptr const c_char);
    if (cmp != 0) { abort(); }
    print_longlong(proc4(), (&buf[0]) as ptr c_char);
    cmp = strcmp("ffffffffffffffff", (&buf[0]) as ptr const c_char);
    if (cmp != 0) { abort(); }
    print_longlong(proc5(), (&buf[0]) as ptr c_char);
    cmp = strcmp("aabbccdd", (&buf[0]) as ptr const c_char);
    if (cmp != 0) { abort(); }
    exit(0);
    return 0;
}
