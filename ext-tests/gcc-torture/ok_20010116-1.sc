// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010116-1.c
// tags: portable c89 needs-libc
// c-note: ok is defined before find (no forward declarations). Pointer
// c-note: subtraction is rewritten as usize byte difference divided by
// c-note: sizeof(Data), then >> 2 as in C; &DataList[0]/p0 + 4 and the pointer
// c-note: casts are inside unsafe. DataList is zero-initialised with [Data{..},..].
struct Data {
    x: i32,
    y: i32,
    z: i32,
}
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn ok(i: i32) -> void {
    if (i != 1) {
        abort();
    }
    exit(0);
}
fn find(first: ptr Data, last: ptr Data) -> void {
    var i: i32 = 0;
    var elems: i32 = 0;
    unsafe {
        elems = (((last as usize) - (first as usize)) / sizeof(Data)) as i32;
    }
    i = elems >> 2;
    for (; i > 0; i -= 1) {
        ok(i);
    }
    abort();
}
fn main() -> i32 {
    var DataList: [4]Data = [Data { x: 0, y: 0, z: 0 }, ..];
    var p0: ptr Data = null;
    var p4: ptr Data = null;
    unsafe {
        p0 = (&DataList[0]) as ptr Data;
        p4 = p0 + 4;
    }
    find(p0, p4);
    return 0;
}
