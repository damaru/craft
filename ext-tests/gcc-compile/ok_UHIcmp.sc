// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/UHIcmp.c
// tags: portable c89 needs-cpp
// c-note: dg target/option lines dropped. The operand macros
// c-note: are expanded form-for-form and the K&R definitions
// c-note: (type r0, r1; type *p0, *p1; with implicit int x0/x1
// c-note: and implicit int return) are normalized to typed
// c-note: parameters. Dereferences, indexing and the address
// c-note: casts in limm/adr operands are inside unsafe; the E1
// c-note: base keeps its alignof mask.
var glob0: c_ushort = 0;
var glob1: c_ushort = 0;
fn reg0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = r0;
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn reg0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = r0;
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn reg0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = r0;
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn reg0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = r0;
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn reg0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = r0;
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn reg0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = r0;
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn reg0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = r0;
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn reg0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = r0;
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = *p0;
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = *p0;
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = *p0;
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = *p0;
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = *p0;
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = *p0;
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = *p0;
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn indreg0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = *p0;
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = (22 as c_ushort);
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = (22 as c_ushort);
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = (22 as c_ushort);
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = (22 as c_ushort);
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = (22 as c_ushort);
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = (22 as c_ushort);
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = (22 as c_ushort);
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn imm0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = (22 as c_ushort);
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn limm0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = ((&glob0) as ptr c_ushort) as c_ushort;
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = *e0;
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = *e0;
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = *e0;
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = *e0;
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    var e1: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = *e0;
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = *e0;
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    var e1: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = *e0;
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adr0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = *e0;
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[(10000000 as usize)];
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[(10000000 as usize)];
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[(10000000 as usize)];
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[(10000000 as usize)];
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = p0[(10000000 as usize)];
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[(10000000 as usize)];
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = p0[(10000000 as usize)];
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrreg0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[(10000000 as usize)];
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    var e1: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    var e1: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn adrx0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e0: ptr c_ushort = null;
    unsafe {
        e0 = (10000000 as usize) as ptr c_ushort;
        lhs = e0[x0 as usize];
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0reg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[x0 as usize];
        rhs = r1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0indreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[x0 as usize];
        rhs = *p1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0imm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[x0 as usize];
        rhs = (33 as c_ushort);
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0limm1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[x0 as usize];
        rhs = ((&glob1) as ptr c_ushort) as c_ushort;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0adr1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = p0[x0 as usize];
        rhs = *e1;
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0adrreg1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[x0 as usize];
        rhs = p1[((1111111 / 4) as usize)];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0adrx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    var e1: ptr c_ushort = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(c_ushort) - (1 as usize))) as ptr c_ushort;
        lhs = p0[x0 as usize];
        rhs = e1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
fn regx0regx1(r0: c_ushort, r1: c_ushort, x0: i32, x1: i32, p0: ptr c_ushort, p1: ptr c_ushort) -> i32 {
    var lhs: c_ushort = 0;
    var rhs: c_ushort = 0;
    unsafe {
        lhs = p0[x0 as usize];
        rhs = p1[x1 as usize];
    }
    if (lhs <= rhs) {
        return 1;
    }
    return 0;
}
