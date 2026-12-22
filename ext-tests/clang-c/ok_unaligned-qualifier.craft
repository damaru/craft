// source: refs/rust/src/llvm-project/clang/test/Sema/unaligned-qualifier.c
// tags: sema
// review: fixed E401: the written global `p1i` is accessed inside a statement-form `unsafe { }` block
// c-note: upstream 4-line -verify (fms-extensions) file: `int
// __unaligned *p1` then `int *p1` is a redefinition with a different
// type. The redefinition error line is dropped; an ok_ file must
// check clean. The well-formed shape is kept as an integer descriptor
// (global ptr does not lower, and there is no __unaligned qualifier):
// a single i32 global p1i stands in for the first (unaligned)
// declaration, and main checks it round-trips. main is added
// (upstream has none).
var p1i: i32 = 0;
fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        p1i = 1;
        if (p1i != 1) { bad += 1; }
        var q: i32 = p1i;
        if (q != 1) { bad += 1; }
    }
    return bad;
}
