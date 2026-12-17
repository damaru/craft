// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20221006-1.c
// tags: portable c99 needs-libc
// c-note: the VLAs M1[len][len]/M2[len][len] become fixed [64][64] buffers
// c-note: indexed by the runtime len (default 4, or atoi(argv[1]) assumed
// c-note: at most 64); the chained M1[i][j] = M2[i][j] = v is sequenced;
// c-note: argv[1] pointer indexing is in unsafe; loop variables get
// c-note: distinct names (a second for (var i) in one block is rejected).
extern "C" {
    fn abort() -> void;
    fn atoi(s: ptr const c_char) -> c_int;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var len: i32 = 4;
    if (argc == 2) {
        unsafe {
            len = atoi(argv[1]) as i32;
        }
    }
    var count: i32 = 0;
    var data: [64]i32 = [0, ..];
    var m1: [64][64]i32 = [[0, ..], ..];
    var m2: [64][64]i32 = [[0, ..], ..];
    for (var i1: i32 = 0; i1 < len; i1 += 1) {
        for (var j1: i32 = 0; j1 < len; j1 += 1) {
            var v: i32 = i1 * len + j1;
            m1[i1][j1] = v;
            m2[i1][j1] = v;
        }
    }
    m2[1][0] = m2[0][1];
    for (var i2: i32 = 0; i2 < len - 1; i2 += 1) {
        for (var j2: i32 = 0; j2 < len; j2 += 1) {
            if (m1[i2 + 1][j2] > m1[i2][j2]) {
                data[m2[i2][j2]] = i2;
            }
        }
    }
    if (data[m2[0][1]] != 1) {
        abort();
    }
    return 0;
}
