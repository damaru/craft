// source: refs/chibicc/test/typedef.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Local typedefs become
// c-note: file-scope type aliases. The variable named t with the same
// c-note: name as its typedef is renamed tv, and the inner typedef
// c-note: shadowing block keeps the outer struct type.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
type MyInt = i32;
type MyInt2 = [4]i32;
type TInt = i32;
struct TStruct { a: i32 }
fn main() -> i32 {
    chk(1, { var x: TInt = 1 as TInt; x });
    chk(1, { var x: TStruct = TStruct { a: 0 }; x.a = 1; x.a });
    chk(1, { var tv: TInt = 1 as TInt; tv });
    chk(2, { var x: TStruct = TStruct { a: 0 }; x.a = 2; x.a });
    chk(4, { var x: TInt = 0 as TInt; sizeof(typeof(x)) as i32 });
    chk(3, { var x: MyInt = 3 as MyInt; x });
    chk(16, { var x: MyInt2 = [0, 0, 0, 0]; sizeof(typeof(x)) as i32 });
    var r: c_int = io.printf("OK\n");
    return 0;
}