// source: refs/tinycc/tests/tests2/30_hanoi.c
// tags: portable c89 needs-libc needs-cpp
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
// c-note: TRUE/FALSE/N become consts (N is used for the printf);
// c-note: the Hanoi prototype is dropped (no forward decls,
// c-note: TI-16) and the towers are [4]i32 globals (N == 4).
use io = cinclude("stdio.h");
const N: i32 = 4;
var A: [4]i32 = [0, ..];
var B: [4]i32 = [0, ..];
var C: [4]i32 = [0, ..];
fn PrintAll() -> void {
    var i: i32 = 0;
    unsafe {
        io.printf("A: ");
        for (i = 0; i < 4; i += 1) {
            io.printf(" %d ", A[i]);
        }
        io.printf("\n");
        io.printf("B: ");
        for (i = 0; i < 4; i += 1) {
            io.printf(" %d ", B[i]);
        }
        io.printf("\n");
        io.printf("C: ");
        for (i = 0; i < 4; i += 1) {
            io.printf(" %d ", C[i]);
        }
        io.printf("\n");
        io.printf("------------------------------------------\n");
    }
}
fn Move(source: ptr i32, dest: ptr i32) -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    var t: i32 = 0;
    unsafe {
        while (i < 4 && source[i] == 0) {
            i += 1;
        }
        while (j < 4 && dest[j] == 0) {
            j += 1;
        }
        dest[j - 1] = source[i];
        source[i] = 0;
        t = dest[j - 1];
    }
    PrintAll();
    return t;
}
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
fn main() -> i32 {
    var i: i32 = 0;
    unsafe {
        for (i = 0; i < 4; i += 1) {
            A[i] = i + 1;
        }
        for (i = 0; i < 4; i += 1) {
            B[i] = 0;
        }
        for (i = 0; i < 4; i += 1) {
            C[i] = 0;
        }
    }
    io.printf("Solution of Tower of Hanoi Problem with %d Disks\n\n", N);
    io.printf("Starting state:\n");
    PrintAll();
    io.printf("\n\nSubsequent states:\n\n");
    unsafe {
        Hanoi(N, (&A[0]) as ptr i32, (&B[0]) as ptr i32, (&C[0]) as ptr i32);
    }
    return 0;
}
