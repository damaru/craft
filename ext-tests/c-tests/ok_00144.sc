// source: refs/c-testsuite/tests/single-exec/00144.c
// tags: portable c89
// review: ok
// c-note: the ternaries are if expressions; i is uninitialised in C and
// reads as 0 here, so the else branches run; (int) q casts the pointer to
// i32; an integer literal cannot be cast directly (E314 on ?0), so the
// C long literal 0l is a typed c_long var zl
fn main() -> i32 { unsafe {
    var i: i32 = 0;
    var zl: c_long = 0;
    var q: ptr i32 = null;
    var p: ptr void = null;
    i = if (i != 0) { 0 } else { zl as i32 };
    p = if (i != 0) { null } else { null };
    p = if (i != 0) { null } else { null };
    p = if (i != 0) { null } else { null };
    q = if (i != 0) { null } else { p as ptr i32 };
    q = if (i != 0) { p as ptr i32 } else { null };
    q = if (i != 0) { q } else { null };
    q = if (i != 0) { null } else { q };
    return q as i32;
} }
