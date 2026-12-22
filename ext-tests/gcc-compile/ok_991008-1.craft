// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991008-1.c
// tags: portable c89 needs-libc
// c-note: the local struct FILE typedef is dropped in favor of the
// c-note: prelude FILE via cinclude stdio.h (io.FILE); mView is read
// c-note: through a temp inside unsafe; while(--__t >= 0) is sequenced.
use io = cinclude("stdio.h");
var mView: i32 = 0;
fn foo(out: ptr io.FILE, var aIndent: i32) -> void {
    var mv: i32 = 0;
    unsafe {
        mv = mView;
    }
    if (0 != mv) {
        aIndent += 1;
        aIndent -= 1;
        {
            var __t: i32 = aIndent;
            while (true) {
                __t -= 1;
                if (!(__t >= 0)) {
                    break;
                }
                io.fputs("  ", out);
            }
        }
    }
    {
        var __t: i32 = aIndent;
        while (true) {
            __t -= 1;
            if (!(__t >= 0)) {
                break;
            }
            io.fputs("  ", out);
        }
    }
}
