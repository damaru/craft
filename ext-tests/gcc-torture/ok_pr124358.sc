// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr124358.c
// tags: portable c89 needs-libc
// c-note: [[gnu::noipa]] and __builtin_abort become dropped/abort. The
// c-note: function-local static u becomes a file-scope var (SafeC has no
// c-note: function-local statics) accessed inside unsafe. The
// c-note: pointer-to-array dereference *(*(p + i) + j) collapses to direct
// c-note: array indexing a[i][j].
extern "C" {
    fn abort() -> void;
}
var u: i32 = 11;
fn foo(d: i32) -> void {
    unsafe {
        if (d != u) { abort(); }
        u += 1;
    }
}
fn main() -> i32 {
    var a: [1][4]i32 = [[11, 12, 13, 14]];
    for (var i: i32 = 0; i < 1; i += 1) {
        for (var j: i32 = 0; j < 4; j += 1) {
            foo(a[i as usize][j as usize]);
        }
    }
    return 0;
}
