// source: refs/chibicc/test/complit.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Compound literals become
// c-note: local variables initialized with the literal value. The nested
// c-note: file-scope compound-literal tree becomes four file-scope Tree
// c-note: variables linked in main inside unsafe; arrow accesses become
// c-note: explicit dereferences. The assignment to the temporary (int){3}
// c-note: has no observable effect and is dropped.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct Tree { val: i32, lhs: ptr Tree, rhs: ptr Tree }
struct PairCI { a: c_char, b: i32 }
var n1: Tree = Tree { val: 1, lhs: null, rhs: null };
var n2: Tree = Tree { val: 2, lhs: null, rhs: null };
var n3: Tree = Tree { val: 3, lhs: null, rhs: null };
var n4: Tree = Tree { val: 4, lhs: null, rhs: null };
var tree: ptr Tree = null;
fn main() -> i32 {
    unsafe {
        n2.lhs = (&n3) as ptr Tree;
        n2.rhs = (&n4) as ptr Tree;
        n1.lhs = (&n2) as ptr Tree;
        tree = (&n1) as ptr Tree;
    }
    chk(1, { var t: i32 = 1; t });
    chk(2, { var a: [3]i32 = [0, 1, 2]; a[2] });
    chk(97, {
        var s: PairCI = PairCI { a: 'a' as c_char, b: 3 };
        s.a as i32
    });
    chk(3, { var x: i32 = 3; var t: i32 = x; t });
    chk(1, { var t: i32 = 0; unsafe { t = (*tree).val; } t });
    chk(2, {
        var t: i32 = 0;
        unsafe {
            var p: ptr Tree = (*tree).lhs;
            t = (*p).val;
        }
        t
    });
    chk(3, {
        var t: i32 = 0;
        unsafe {
            var p: ptr Tree = (*tree).lhs;
            var q: ptr Tree = (*p).lhs;
            t = (*q).val;
        }
        t
    });
    chk(4, {
        var t: i32 = 0;
        unsafe {
            var p: ptr Tree = (*tree).lhs;
            var q: ptr Tree = (*p).rhs;
            t = (*q).val;
        }
        t
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}