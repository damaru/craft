// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010717-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}

fn main() -> i32 {
    var i: i32 = -16;
    var j: i32 = 1;
    var u: c_ulong = (i + j) as c_ulong;
    var r1: c_ulong = u >> (1 as c_ulong);
    var r2: c_ulong = ((i + j) as c_ulong) >> (1 as c_ulong);
    if r1 != r2 {
        abort();
    }
    return 0;
}
