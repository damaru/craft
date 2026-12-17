// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr48814-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __noinline__ attribute is dropped; arr[count++] = incr()
// c-note: is sequenced explicitly as: save the old count as the
// c-note: index, increment count (post-increment), then call incr
// c-note: and store; var globals arr/count are in unsafe.
var arr: [4]i32 = [1, 2, 3, 4];
var count: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn incr() -> i32 {
    unsafe {
        count += 1;
        return count;
    }
}
fn main() -> i32 {
    var idx: i32 = 0;
    unsafe {
        idx = count;
        count += 1;
    }
    var val: i32 = incr();
    unsafe {
        arr[idx] = val;
        if (count != 2) {
            abort();
        }
        if (arr[count] != 3) {
            abort();
        }
    }
    return 0;
}
