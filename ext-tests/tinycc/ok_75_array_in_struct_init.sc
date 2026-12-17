// source: refs/tinycc/tests/tests2/75_array_in_struct_init.c
// tags: portable c89 needs-libc
// run: cases[0].c[0]=73400320
// run: cases[0].c[1]=262144
// run: cases[0].c[2]=805567999
// run: cases[0].c[3]=-1
// run: cases[0].b=1
// run: cases[0].e=2
// run: cases[0].k=1
// run:
// run: cases[1].c[0]=879754751
// run: cases[1].c[1]=262144
// run: cases[1].c[2]=262144
// run: cases[1].c[3]=805567999
// run: cases[1].b=2
// run: cases[1].e=3
// run: cases[1].k=2
// run:
// run: cases[2].c[0]=879754751
// run: cases[2].c[1]=805567999
// run: cases[2].c[2]=262144
// run: cases[2].c[3]=805567999
// run: cases[2].b=1
// run: cases[2].e=3
// run: cases[2].k=2
// run:
// run: cases[3].c[0]=879754751
// run: cases[3].c[1]=805830143
// run: cases[3].c[2]=524288
// run: cases[3].c[3]=-1
// run: cases[3].b=1
// run: cases[3].e=2
// run: cases[3].k=1
// run:
// run: cases[4].c[0]=879754751
// run: cases[4].c[1]=805830143
// run: cases[4].c[2]=1048576
// run: cases[4].c[3]=805830143
// run: cases[4].b=1
// run: cases[4].e=3
// run: cases[4].k=1
// run:
// run: cases[5].c[0]=879754751
// run: cases[5].c[1]=805830143
// run: cases[5].c[2]=262144
// run: cases[5].c[3]=262144
// run: cases[5].b=1
// run: cases[5].e=3
// run: cases[5].k=1
// run:
// run: cases[6].c[0]=73400320
// run: cases[6].c[1]=807403007
// run: cases[6].c[2]=807403007
// run: cases[6].c[3]=-1
// run: cases[6].b=1
// run: cases[6].e=2
// run: cases[6].k=1
// run:
// run: cases[7].c[0]=839122431
// run: cases[7].c[1]=2097152
// run: cases[7].c[2]=807403007
// run: cases[7].c[3]=-1
// run: cases[7].b=0
// run: cases[7].e=2
// run: cases[7].k=1
// run:
// run: cases[8].c[0]=67108864
// run: cases[8].c[1]=807403007
// run: cases[8].c[2]=134217728
// run: cases[8].c[3]=-1
// run: cases[8].b=0
// run: cases[8].e=2
// run: cases[8].k=0
// run:
// c-note: The flat PT initialiser list (63 scalar expressions) is
// c-note: regrouped into the 9 struct values; the (I)/L-suffixed
// c-note: expressions are folded to their integer values. cases is
// c-note: a var global, so element reads are copied out in unsafe.
use io = cinclude("stdio.h");
struct pt { c: [4]c_long, b: c_long, e: c_long, k: c_long }
var cases: [9]pt = [
    pt { c: [73400320, 262144, 805567999, -1], b: 1, e: 2, k: 1 },
    pt { c: [879754751, 262144, 262144, 805567999], b: 2, e: 3, k: 2 },
    pt { c: [879754751, 805567999, 262144, 805567999], b: 1, e: 3, k: 2 },
    pt { c: [879754751, 805830143, 524288, -1], b: 1, e: 2, k: 1 },
    pt { c: [879754751, 805830143, 1048576, 805830143], b: 1, e: 3, k: 1 },
    pt { c: [879754751, 805830143, 262144, 262144], b: 1, e: 3, k: 1 },
    pt { c: [73400320, 807403007, 807403007, -1], b: 1, e: 2, k: 1 },
    pt { c: [839122431, 2097152, 807403007, -1], b: 0, e: 2, k: 1 },
    pt { c: [67108864, 807403007, 134217728, -1], b: 0, e: 2, k: 0 }
];
fn main() -> i32 {
    var j: i32 = 0;
    var i: i32 = 0;
    var v: c_long = 0;
    for (j = 0; j < 9; j += 1) {
        for (i = 0; i < 4; i += 1) {
            unsafe { v = cases[j].c[i]; }
            io.printf("cases[%d].c[%d]=%ld\n", j, i, v);
        }
        unsafe { v = cases[j].b; }
        io.printf("cases[%d].b=%ld\n", j, v);
        unsafe { v = cases[j].e; }
        io.printf("cases[%d].e=%ld\n", j, v);
        unsafe { v = cases[j].k; }
        io.printf("cases[%d].k=%ld\n", j, v);
        io.printf("\n");
    }
    return 0;
}
