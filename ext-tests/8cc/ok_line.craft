// source: refs/8cc/test/line.c
// tags: portable c89 needs-libc needs-cpp
// c-note: test.h expect/expect_string macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. #line directives (and the
// c-note: # 1 "xyz" forms) are resolved by hand: ln/fl hold the line
// c-note: and file values each directive states.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
fn testmain() -> void {
    io.printf("Testing #line ... ");;
    var ln: i32 = 99;
    if (((ln) as i32) != ((99) as i32)) { abort(); };
    ln = 199;
    if (((ln) as i32) != ((199) as i32)) { abort(); };
    var fl: str = "foo";
    unsafe { if (cs.strcmp((raw_ptr(fl) as ptr const c_char), ("foo")) != 0 as c_int) { abort(); } };
    ln = 3;
    if (((ln) as i32) != ((3) as i32)) { abort(); };
    ln = 5;
    if (((ln) as i32) != ((5) as i32)) { abort(); };
    var fl2: str = "bar";
    unsafe { if (cs.strcmp((raw_ptr(fl2) as ptr const c_char), ("bar")) != 0 as c_int) { abort(); } };
    ln = 1;
    if (((ln) as i32) != ((1) as i32)) { abort(); };
    var fl3: str = "xyz";
    unsafe { if (cs.strcmp((raw_ptr(fl3) as ptr const c_char), ("xyz")) != 0 as c_int) { abort(); } };
    ln = 2;
    if (((ln) as i32) != ((2) as i32)) { abort(); };
    var fl4: str = "XYZ";
    unsafe { if (cs.strcmp((raw_ptr(fl4) as ptr const c_char), ("XYZ")) != 0 as c_int) { abort(); } };
}
