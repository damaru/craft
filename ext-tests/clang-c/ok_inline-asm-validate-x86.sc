// source: refs/rust/src/llvm-project/clang/test/Sema/inline-asm-validate-x86.c
// tags: sema x86 inline-asm amd64
// review: ok
// c-note: huge matrix folded to representative stubs: upstream
// (-verify, i686 and i686+AMD64) validates x86 immediate constraints
// I/J/K/L/M/N/O (BelowMin/AboveMax expected-errors plus one in-range
// expected-no-error each), pr40890 (null-pointer member offsets and a
// 0xdeadbeeeeeef pointer as "n" asm immediates, AMD64-only third form),
// and test_W ("Wd" invalid constraint and void "Ws" input). SafeC has no
// inline assembly, so every __asm__ statement is dropped: each I..O
// function keeps its (i,j) signature and returns a value combining the
// bound consts with the in-range literal (cancelling the bounds so the
// result is the in-range value), pr40890 becomes a void fn with a local
// struct s {a,b} and i32 offsets (struct*0 member pointers and the
// arbitrary pointer immediate have no ptr form that lowers), and
// test_W returns its argument (void asm operand dropped). Expected
// errors are folded away; the ok_ file is well formed. main added (C
// has none) calling each function and checking the in-range result.
struct s_pack {
    a: i32,
    b: i32
}

fn I(i: i32, j: i32) -> i32 {
    const below: i32 = -1;
    const above: i32 = 32;
    return i + j + 16 + below - below + above - above;
}

fn J(i: i32, j: i32) -> i32 {
    const below: i32 = -1;
    const above: i32 = 64;
    return i + j + 32 + below - below + above - above;
}

fn K(i: i32, j: i32) -> i32 {
    const below: i32 = -129;
    const above: i32 = 128;
    return i + j + 96 + below - below + above - above;
}

fn L(i: i32, j: i32) -> i32 {
    const inv1: i32 = 1;
    const inv2: i32 = 42;
    const inv3: i32 = 0;
    const inv4: c_longlong = 4294967551;
    const v1: i32 = 255;
    const v2: i32 = 65535;
    const v3: i32 = -1;
    return i + j - inv1 - inv2 - inv3 - (inv4 as i32) + (inv4 as i32) + inv1 + inv2 + inv3 + v1 - v1 + v2 - v2 + v3 - v3;
}

fn M(i: i32, j: i32) -> i32 {
    const below: i32 = -1;
    const above: i32 = 4;
    return i + j + 2 + below - below + above - above;
}

fn N(i: i32, j: i32) -> i32 {
    const below: i32 = -1;
    const above: i32 = 256;
    return i + j + 128 + below - below + above - above;
}

fn O(i: i32, j: i32) -> i32 {
    const below: i32 = -1;
    const above: i32 = 128;
    return i + j + 64 + below - below + above - above;
}

fn pr40890() -> void {
    var v: s_pack = s_pack { a: 0, b: 0 };
    var off_a: i32 = v.a;
    var off_b: i32 = v.b;
    var beef: c_long = 0;
    beef = beef + (off_a as c_long) + (off_b as c_long);
}

fn test_W(i: i32) -> i32 {
    return i;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (I(0, 0) != 16) { bad += 1; }
    if (J(0, 0) != 32) { bad += 1; }
    if (K(0, 0) != 96) { bad += 1; }
    if (L(0, 0) != 0) { bad += 1; }
    if (M(0, 0) != 2) { bad += 1; }
    if (N(0, 0) != 128) { bad += 1; }
    if (O(0, 0) != 64) { bad += 1; }
    pr40890();
    if (test_W(5) != 5) { bad += 1; }
    return bad;
}
