// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020423-1.c
// tags: portable c89 needs-libc
// c-note: each mixed signed/unsigned expression is converted explicitly
// c-note: at the first unsigned operand as C's usual conversions do.
use libc = cinclude("stdlib.h");
fn main() -> i32 {
    var my_int: i32 = 924;
    var result: c_uint = 0;
    result = (((((my_int * 2) + 4) as c_uint) - (8 as c_uint)) / (2 as c_uint));
    if (result != (922 as c_uint)) {
        libc.abort();
    }
    result = (((((my_int * 2) as c_uint) - (4 as c_uint)) + (2 as c_uint)) / (2 as c_uint));
    if (result != (923 as c_uint)) {
        libc.abort();
    }
    result = ((((((my_int + 2) * 2) as c_uint) - (8 as c_uint)) - (4 as c_uint)) / (2 as c_uint));
    if (result != (920 as c_uint)) {
        libc.abort();
    }
    result = (((((my_int + 2) * 2) as c_uint) - ((8 as c_uint) + (4 as c_uint))) / (2 as c_uint));
    if (result != (920 as c_uint)) {
        libc.abort();
    }
    result = (((((my_int * 4) as c_uint) + (2 as c_uint)) - (4 as c_uint)) / (2 as c_uint));
    if (result != (1847 as c_uint)) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
