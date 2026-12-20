// source: refs/c-testsuite/tests/single-exec/00181.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// c-note: ptr has no Index impl, so source[i] is *(source + i) and the
// two stores step into a local pointer; the params of Move are var since
// they are written through; TRUE and FALSE are never used and are dropped; N is 4; the
// arrays are passed to the pointer parameters with raw_ptr; the && loops
// compare with 0 because SafeC's && takes bools; the trailing spaces of
// the run lines are trimmed by the runner's header reader, so they will
// need attention when the area mode becomes run
// run: Solution of Tower of Hanoi Problem with 4 Disks
// run:
// run: Starting state:
// run: A:  1  2  3  4 
// run: B:  0  0  0  0 
// run: C:  0  0  0  0 
// run: ------------------------------------------
// run:
// run:
// run: Subsequent states:
// run:
// run: A:  0  2  3  4 
// run: B:  0  0  0  0 
// run: C:  0  0  0  1 
// run: ------------------------------------------
// run: A:  0  0  3  4 
// run: B:  0  0  0  2 
// run: C:  0  0  0  1 
// run: ------------------------------------------
// run: A:  0  0  3  4 
// run: B:  0  0  1  2 
// run: C:  0  0  0  0 
// run: ------------------------------------------
// run: A:  0  0  0  4 
// run: B:  0  0  1  2 
// run: C:  0  0  0  3 
// run: ------------------------------------------
// run: A:  0  0  1  4 
// run: B:  0  0  0  2 
// run: C:  0  0  0  3 
// run: ------------------------------------------
// run: A:  0  0  1  4 
// run: B:  0  0  0  0 
// run: C:  0  0  2  3 
// run: ------------------------------------------
// run: A:  0  0  0  4 
// run: B:  0  0  0  0 
// run: C:  0  1  2  3 
// run: ------------------------------------------
// run: A:  0  0  0  0 
// run: B:  0  0  0  4 
// run: C:  0  1  2  3 
// run: ------------------------------------------
// run: A:  0  0  0  0 
// run: B:  0  0  1  4 
// run: C:  0  0  2  3 
// run: ------------------------------------------
// run: A:  0  0  0  2 
// run: B:  0  0  1  4 
// run: C:  0  0  0  3 
// run: ------------------------------------------
// run: A:  0  0  1  2 
// run: B:  0  0  0  4 
// run: C:  0  0  0  3 
// run: ------------------------------------------
// run: A:  0  0  1  2 
// run: B:  0  0  3  4 
// run: C:  0  0  0  0 
// run: ------------------------------------------
// run: A:  0  0  0  2 
// run: B:  0  0  3  4 
// run: C:  0  0  0  1 
// run: ------------------------------------------
// run: A:  0  0  0  0 
// run: B:  0  2  3  4 
// run: C:  0  0  0  1 
// run: ------------------------------------------
// run: A:  0  0  0  0 
// run: B:  1  2  3  4 
// run: C:  0  0  0  0 
// run: ------------------------------------------
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const N: i32 = 4;
var A: [N]i32 = [0, ..];
var B: [N]i32 = [0, ..];
var C: [N]i32 = [0, ..];
fn PrintAll() -> void { unsafe {
    var i: i32 = 0;
    var r0: c_int = printf("A: ");
    for (i = 0; i < N; i += 1) {
        var r1: c_int = printf(" %d ", A[i]);
    }
    var r2: c_int = printf("\n");
    var r3: c_int = printf("B: ");
    for (i = 0; i < N; i += 1) {
        var r4: c_int = printf(" %d ", B[i]);
    }
    var r5: c_int = printf("\n");
    var r6: c_int = printf("C: ");
    for (i = 0; i < N; i += 1) {
        var r7: c_int = printf(" %d ", C[i]);
    }
    var r8: c_int = printf("\n");
    var r9: c_int = printf("------------------------------------------\n");
    return;
} }
fn Move(var source: ptr i32, var dest: ptr i32) -> i32 { unsafe {
    var i: i32 = 0;
    var j: i32 = 0;
    while (i < N && *(source + i) == 0) {
        i += 1;
    }
    while (j < N && *(dest + j) == 0) {
        j += 1;
    }
    var y: ptr i32 = dest + (j - 1);
    *y = *(source + i);
    var z: ptr i32 = source + i;
    *z = 0;
    PrintAll();
    return *(dest + (j - 1));
} }
fn Hanoi(n: i32, source: ptr i32, dest: ptr i32, spare: ptr i32) -> void {
    if (n == 1) {
        Move(source, dest);
        return;
    }
    Hanoi(n - 1, source, spare, dest);
    Move(source, dest);
    Hanoi(n - 1, spare, dest, source);
    return;
}
fn main() -> i32 { unsafe {
    var i: i32 = 0;
    for (i = 0; i < N; i += 1) {
        A[i] = i + 1;
    }
    for (i = 0; i < N; i += 1) {
        B[i] = 0;
    }
    for (i = 0; i < N; i += 1) {
        C[i] = 0;
    }
    var r1: c_int = printf("Solution of Tower of Hanoi Problem with %d Disks\n\n", N);
    var r2: c_int = printf("Starting state:\n");
    PrintAll();
    var r3: c_int = printf("\n\nSubsequent states:\n\n");
    Hanoi(N, raw_ptr(A), raw_ptr(B), raw_ptr(C));
    return 0;
} }
