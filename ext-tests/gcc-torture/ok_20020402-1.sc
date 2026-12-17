// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020402-1.c
// tags: portable c89 needs-libc
// c-note: listSmall is zero-initialised before its two elements are filled
// c-note: by the first loop; SMALL_N and NUM_ELEM are expanded.
use libc = cinclude("stdlib.h");
fn main() -> i32 {
    var listElem: [4]i32 = [30, 2, 10, 5];
    var listSmall: [2]i32 = [0, 0];
    var i: i32 = 0;
    var j: i32 = 0;
    var posGreatest: i32 = 0 - 1;
    var greatest: i32 = 0 - 1;
    for (i = 0; i < 2; i += 1) {
        listSmall[i] = listElem[i];
        if (listElem[i] > greatest) {
            posGreatest = i;
            greatest = listElem[i];
        }
    }
    for (i = 2; i < 4; i += 1) {
        if (listElem[i] < greatest) {
            listSmall[posGreatest] = listElem[i];
            posGreatest = 0;
            greatest = listSmall[0];
            for (j = 1; j < 2; j += 1) {
                if (listSmall[j] > greatest) {
                    posGreatest = j;
                    greatest = listSmall[j];
                }
            }
        }
    }
    if (listSmall[0] != 5 || listSmall[1] != 2) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
