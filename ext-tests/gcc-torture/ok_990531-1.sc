// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990531-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous union becomes DataUnion and its field
// c-note: accesses are in unsafe; sizeof(long) is spelled
// c-note: sizeof(c_long); 0xdeadbeef is composed from 16-bit chunks
// c-note: as c_ulong because the full literal exceeds i32 max.
union DataUnion {
    word: c_ulong,
    byte: [4]c_uchar,
}
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bad(reg: i32, inWord: c_ulong) -> c_ulong {
    var data: DataUnion = DataUnion { word: 0, byte: [0, ..] };
    unsafe {
        data.word = inWord;
        data.byte[reg] = 0;
        return data.word;
    }
}
fn main() -> i32 {
    var dead: c_ulong = ((0xdead as c_ulong) * (65536 as c_ulong)) + (0xbeef as c_ulong);
    if (sizeof(c_long) != (4 as usize)) {
        exit(0);
    }
    if (bad(0, dead) == dead) {
        abort();
    }
    exit(0);
    return 0;
}
