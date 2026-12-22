// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980505-2.c
// tags: portable c89 needs-libc
// c-note: typedefs Uint16/Uint become type aliases; the function-local
// c-note: static array values becomes a local initialized array; the
// c-note: local token is renamed tok (token shadows a prelude name).
type Uint16 = c_ushort;
type Uint = c_uint;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> Uint {
    var tok: Uint16 = 0;
    var count: Uint = 0;
    var values: [1]Uint16 = [0x9300];
    tok = values[0];
    count = (tok >> 8) as Uint;
    return count;
}
fn main() -> i32 {
    if (f() != 0x93) {
        abort();
    }
    exit(0);
    return 0;
}
