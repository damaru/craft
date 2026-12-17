// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/multi-ix.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the 40 distinct int[CHUNK] arrays a0..a39 and the variadic
// c-note: s/z/c helpers (va_start/va_arg) are concretized to one
// c-note: [40][500] array with loops in the same va_arg traversal order:
// c-note: s writes a[k][0] = 39-k, the indices are read back, z zeroes
// c-note: each array, a[k][idx] = idx is stored, and c verifies
// c-note: a[k][39-k] == 39-k. CHUNK is 500 (STACK_SIZE undefined).
// c-note: __builtin_memset in z becomes the zeroing loop.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(n: i32) -> void {
    var arr: [40][500]i32 = [[0, ..], ..];
    var idxs: [40]i32 = [0, ..];
    var iter: i32 = 0;
    while (iter < n) {
        for (var ka: i32 = 0; ka < 40; ka += 1) {
            arr[ka][0] = 39 - ka;
        }
        for (var kb: i32 = 0; kb < 40; kb += 1) {
            idxs[kb] = arr[kb][0];
        }
        for (var kc: i32 = 0; kc < 40; kc += 1) {
            for (var km: i32 = 0; km < 500; km += 1) {
                arr[kc][km] = 0;
            }
        }
        for (var kd: i32 = 0; kd < 40; kd += 1) {
            arr[kd][idxs[kd]] = idxs[kd];
        }
        for (var ke: i32 = 0; ke < 40; ke += 1) {
            if (arr[ke][39 - ke] != (39 - ke)) {
                abort();
            }
        }
        iter += 1;
    }
}
fn main() -> i32 {
    if (500 < 40) {
        exit(0);
    }
    f(1);
    exit(0);
    return 0;
}
