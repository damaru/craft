// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xmtst.c
// tags: portable c89
// c-note: raw-pointer indexing p[i] is placed inside unsafe blocks
// c-note: (E400 gate); p3/p4 assign to parameter a, so it is var.
// c-note: p2 returns the C comparison result (int 0/1), so the bool
// c-note: comparison is cast back with as i32.
fn p1(b: i32, p: ptr i32, a: i32) -> i32 {
    unsafe {
        p[0] = p[1];
        return p[0];
    }
}

fn p2(b: i32, p: ptr i32, a: i32) -> i32 {
    unsafe {
        p[0] = p[1];
        return (p[0] == 0) as i32;
    }
}

fn p3(b: i32, p: ptr i32, var a: i32) -> i32 {
    unsafe {
        p[0] = p[1];
        a = p[0];
    }
    if (a != 0) { return 0; }
    return a;
}

fn p4(b: i32, p: ptr i32, var a: i32) -> i32 {
    unsafe {
        a = p[1];
        p[0] = p[1];
    }
    if (a != 0) { return 0; }
    return a;
}
