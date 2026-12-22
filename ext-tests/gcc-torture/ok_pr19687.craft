// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr19687.c
// tags: portable c89 needs-libc
// c-note: union field reads of t.j are inside unsafe; the zero union
// c-note: value is spelled by setting the i member to 0.
extern "C" {
    fn abort() -> void;
}
union U { i: i32, j: [4]i32 }
fn main() -> i32 {
    var t: U = U { i: 0 };
    for (var i: usize = 0; i < 4; i += 1) {
        var v: i32 = 0;
        unsafe { v = t.j[i]; }
        if (v != 0) { abort(); }
    }
    return 0;
}
