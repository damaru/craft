// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/gen_tst.c
// tags: portable c89 needs-libc
// c-note: dg -std=gnu89 dropped. K&R definitions with implicit
// c-note: int returns normalized (a return 0 is added where the C
// c-note: bodies fall off the end). The E0/E1-style #define macros
// c-note: are only named inside the generated strings, so they are
// c-note: dropped; glob0/glob1 are kept. char *a0[]/a1[] become var
// c-note: [8]str arrays read inside unsafe. printf comes from
// c-note: cinclude stdio.h; main falls off the end in C.

use io = cinclude("stdio.h");
var glob0: i32 = 0;
var glob1: i32 = 0;
var a0: [8]str = ["reg0", "indreg0", "imm0", "limm0", "adr0", "adrreg0", "adrx0", "regx0"];
var a1: [8]str = ["reg1", "indreg1", "imm1", "limm1", "adr1", "adrreg1", "adrx1", "regx1"];
fn main_compare() -> i32 {
    for (var i0: i32 = 0; i0 < 8; i0 += 1) {
        for (var i1: i32 = 0; i1 < 8; i1 += 1) {
            var s0: str = "";
            var s1: str = "";
            unsafe {
                s0 = a0[i0 as usize];
                s1 = a1[i1 as usize];
            }
            io.printf("%s%s_cmp (r0, r1, x0, x1, p0, p1)\n", s0, s1);
            io.printf("type r0, r1;  type *p0, *p1;\n");
            io.printf("{if (%s <= %s) return 1; else return 0;}\n\n", s0, s1, s0);
        }
    }
    return 0;
}
fn main_assign() -> i32 {
    for (var i0: i32 = 0; i0 < 8; i0 += 1) {
        if (i0 < 2 || i0 > 3) {
            for (var i1: i32 = 0; i1 < 8; i1 += 1) {
                var s0: str = "";
                var s1: str = "";
                unsafe {
                    s0 = a0[i0 as usize];
                    s1 = a1[i1 as usize];
                }
                io.printf("%s%s_set (r0, r1, x0, x1, p0, p1)\n", s0, s1);
                io.printf("type r0, r1;  type *p0, *p1;\n");
                io.printf("{%s = %s;  }\n\n", s0, s1);
            }
        }
    }
    return 0;
}
fn main() -> i32 {
    main_assign();
    return 0;
}
