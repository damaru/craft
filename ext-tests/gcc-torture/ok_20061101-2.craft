// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20061101-2.c
// tags: portable c89 needs-libc
// c-note: C long becomes c_long and the int * long product casts outgo
// c-note: to c_long explicitly.
extern "C" {
    fn abort() -> void;
}
fn tar(i: c_long) -> c_long {
    if (i != (36863 as c_long)) {
        abort();
    }
    return -1 as c_long;
}
fn bug(q: i32, bcount: c_long) -> void {
    var j: c_long = 0 as c_long;
    var outgo: i32 = 0;
    while (j != (-1 as c_long)) {
        outgo += 1;
        if (outgo > q - 1) {
            outgo = q - 1;
        }
        j = tar((outgo as c_long) * bcount);
    }
}
fn main() -> i32 {
    bug(5, 36863 as c_long);
    return 0;
}
