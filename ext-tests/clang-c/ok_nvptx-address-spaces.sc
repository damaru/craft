// source: refs/rust/src/llvm-project/clang/test/Sema/nvptx-address-spaces.c
// tags: sema
// review: ok
// c-note: upstream is a ten-function -verify matrix for NVPTX address spaces:
// p1..p5/pi/pc take a pointer in address space 0..5/999/local and return it
// as a plain void* (spaces 2 and 999 and local are errors), and r0/r1/r2
// return a space-1 pointer from plain or space-1 parameters (r1 is an
// error). SafeC has no address spaces and a ptr parameter does not lower
// (E600-slice), so every pointer is an i32 descriptor carrying its space
// number and the functions keep their C signatures with i32 in place of
// void*: each returns its argument, the well-formed shape. The space
// mismatch diagnostics are dropped. main is added (C has none) and calls
// every function once.
fn p1(p: i32) -> i32 {
    return p;
}

fn p2(p: i32) -> i32 {
    return p;
}

fn p3(p: i32) -> i32 {
    return p;
}

fn p4(p: i32) -> i32 {
    return p;
}

fn p5(p: i32) -> i32 {
    return p;
}

fn pi(p: i32) -> i32 {
    return p;
}

fn pc(p: i32) -> i32 {
    return p;
}

fn r0(p: i32) -> i32 {
    return p;
}

fn r1(p: i32) -> i32 {
    return p;
}

fn r2(p: i32) -> i32 {
    return p;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (p1(0) != 0) { bad += 1; }
    if (p2(2) != 2) { bad += 1; }
    if (p3(3) != 3) { bad += 1; }
    if (p4(4) != 4) { bad += 1; }
    if (p5(5) != 5) { bad += 1; }
    if (pi(999) != 999) { bad += 1; }
    if (pc(1) != 1) { bad += 1; }
    if (r0(1) != 1) { bad += 1; }
    if (r1(0) != 0) { bad += 1; }
    if (r2(0) != 0) { bad += 1; }
    return bad;
}
