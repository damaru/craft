// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65427.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the vector_size(8 * sizeof(int)) typedef V is rewritten
// c-note: as [8]i32 lanes with an elementwise xor loop (the purely
// c-note: scalar-equivalent form of the vector xor); the do-while
// c-note: becomes while(true) with a break test; __builtin_memcmp
// c-note: becomes an elementwise compare loop; noinline/noclone
// c-note: dropped; globals renamed ga..gf, accessed in unsafe.
extern "C" {
    fn abort() -> void;
}
var ga: [8]i32 = [0, ..];
var gb: [8]i32 = [0, ..];
var gc_: [8]i32 = [0, ..];
var gd: [8]i32 = [0, ..];
var ge: [8]i32 = [0, ..];
var gf: [8]i32 = [0, ..];
fn foo_fn(x: i32, y: i32) -> void {
    unsafe {
        while (true) {
            if (x != 0) {
                for (var kk: i32 = 0; kk < 8; kk += 1) {
                    gd[kk as usize] = ga[kk as usize] ^ gc_[kk as usize];
                }
            } else {
                for (var jj: i32 = 0; jj < 8; jj += 1) {
                    gd[jj as usize] = ga[jj as usize] ^ gb[jj as usize];
                }
            }
            if (y == 0) {
                break;
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        ga = [1, 2, 3, 4, 5, 6, 7, 8];
        gb = [64, 128, 64, 128, 64, 128, 64, 128];
        ge = [65, 130, 67, 132, 69, 134, 71, 136];
        foo_fn(0, 0);
        for (var i: i32 = 0; i < 8; i += 1) {
            if (gd[i as usize] != ge[i as usize]) {
                abort();
            }
        }
        gc_ = [128, 64, 128, 64, 128, 64, 128, 64];
        gf = [129, 66, 131, 68, 133, 70, 135, 72];
        foo_fn(1, 0);
        for (var j: i32 = 0; j < 8; j += 1) {
            if (gd[j as usize] != gf[j as usize]) {
                abort();
            }
        }
    }
    return 0;
}
