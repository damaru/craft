// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031125-2.c
// tags: portable c89
// c-note: buf[4 * 8] becomes [32]i32; i is zero-initialised
// c-note: (uninitialised in C); the for(; i < 2 * n;) loop has no
// c-note: increment in C and none is added; for(; n;); becomes a
// c-note: while loop.
struct BlobSpan {
    right: i32
}
fn render_blob_line(blobdata: BlobSpan) -> void {
    var buf: [32]i32 = [0, ..];
    var data: ptr i32 = (&buf[0]) as ptr i32;
    var i: i32 = 0;
    var n: i32 = 0;
    if (blobdata.right != 0) {
        n += 1;
    }
    if (n != 0) {
        while (i < 2 * n) {
            unsafe {
                data[i as usize] = 0;
            }
        }
    }
    n = n * 2;
    while (n != 0) {
    }
}
