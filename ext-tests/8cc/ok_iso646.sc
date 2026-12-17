// source: refs/8cc/test/iso646.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect_string(a, b) is expanded by hand to a
// c-note: strcmp-on-mismatch abort; print("...") is written as the
// c-note: printf of the same Testing text. The <iso646.h> alternative
// c-note: tokens and the stringify macros SS/S are resolved by hand:
// c-note: each comparison names the token spelling stringify produces.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
fn testmain() -> void {
    io.printf("Testing iso646 ... ");;
    unsafe { if (cs.strcmp(("&&"), ("&&")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("&="), ("&=")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("&"), ("&")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("|"), ("|")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("~"), ("~")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("!"), ("!")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("!="), ("!=")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("||"), ("||")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("|="), ("|=")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("^"), ("^")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("^="), ("^=")) != 0 as c_int) { abort(); } };
}
