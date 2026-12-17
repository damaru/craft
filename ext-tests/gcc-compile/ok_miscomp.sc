// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/miscomp.c
// tags: portable c89 needs-libc gcc-ext
// c-note: foo is defined before main (the forward prototype is
// c-note: dropped; forward declarations are E116/E201). The
// c-note: incidental __builtin_printf is rewritten as libc printf
// c-note: via cinclude stdio.h. main falls off the end in C;
// c-note: return 0 is added.
use io = cinclude("stdio.h");
fn foo(TheLong: c_ulong) -> c_uchar {
    return (TheLong & (255 as c_ulong)) as c_uchar;
}
fn main() -> i32 {
    var AChar: c_uchar = 0;
    var ALong: c_ulong = 305419896;
    AChar = foo(ALong);
    io.printf("AChar = %x\n", AChar as i32);
    return 0;
}
