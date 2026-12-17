// source: refs/tinycc/tests/tests2/31_args.c
// tags: portable c89 needs-libc
// run: hello world 6
// run: arg 1: arg1
// run: arg 2: arg2
// run: arg 3: arg3
// run: arg 4: arg4
// run: arg 5: arg5
use io = cinclude("stdio.h");
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var Count: i32 = 0;
    io.printf("hello world %d\n", argc);
    for (Count = 1; Count < argc; Count += 1) {
        unsafe {
            io.printf("arg %d: %s\n", Count, argv[Count]);
        }
    }
    return 0;
}
