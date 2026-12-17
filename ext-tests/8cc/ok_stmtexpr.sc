// source: refs/8cc/test/stmtexpr.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expectf macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. GNU statement expressions
// c-note: ({ ...; }) are sequenced into plain assignments to a temp.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing statement expression ... ");;
    var r: i32 = 1;
    r = 2;
    r = 3;
    if (((r) as i32) != ((3) as i32)) { abort(); };
    var rf: f32 = 1.0 as f32;
    rf = 2.0 as f32;
    rf = 3.0 as f32;
    if (((rf) as f32) != ((3.0) as f32)) { abort(); };
    var a5: i32 = 5;
    if (((a5) as i32) != ((5) as i32)) { abort(); };
}
