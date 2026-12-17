// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/SIset.c
// tags: portable c89 needs-cpp
// c-note: dg target/option lines dropped. The operand macros
// c-note: are expanded form-for-form and the K&R definitions
// c-note: (type r0, r1; type *p0, *p1; with implicit int x0/x1
// c-note: and implicit int return) are normalized to typed
// c-note: parameters (a return 0 is added where the C bodies
// c-note: fall off the end). Dereferences, indexing and
// c-note: address casts are inside unsafe; the E1 base keeps
// c-note: its alignof mask. r0 is a var parameter.

var glob0: i32 = 0;
var glob1: i32 = 0;
fn reg0reg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = r1;
        r0 = rhs;
    }
    return 0;
}
fn reg0indreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = *p1;
        r0 = rhs;
    }
    return 0;
}
fn reg0imm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = (33 as i32);
        r0 = rhs;
    }
    return 0;
}
fn reg0limm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = ((&glob1) as ptr i32) as i32;
        r0 = rhs;
    }
    return 0;
}
fn reg0adr1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = *e1;
        r0 = rhs;
    }
    return 0;
}
fn reg0adrreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[((1111111 / 4) as usize)];
        r0 = rhs;
    }
    return 0;
}
fn reg0adrx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = e1[x1 as usize];
        r0 = rhs;
    }
    return 0;
}
fn reg0regx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[x1 as usize];
        r0 = rhs;
    }
    return 0;
}
fn indreg0reg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = r1;
        *p0 = rhs;
    }
    return 0;
}
fn indreg0indreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = *p1;
        *p0 = rhs;
    }
    return 0;
}
fn indreg0imm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = (33 as i32);
        *p0 = rhs;
    }
    return 0;
}
fn indreg0limm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = ((&glob1) as ptr i32) as i32;
        *p0 = rhs;
    }
    return 0;
}
fn indreg0adr1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = *e1;
        *p0 = rhs;
    }
    return 0;
}
fn indreg0adrreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[((1111111 / 4) as usize)];
        *p0 = rhs;
    }
    return 0;
}
fn indreg0adrx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = e1[x1 as usize];
        *p0 = rhs;
    }
    return 0;
}
fn indreg0regx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[x1 as usize];
        *p0 = rhs;
    }
    return 0;
}
fn adr0reg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = r1;
        *e0 = rhs;
    }
    return 0;
}
fn adr0indreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = *p1;
        *e0 = rhs;
    }
    return 0;
}
fn adr0imm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = (33 as i32);
        *e0 = rhs;
    }
    return 0;
}
fn adr0limm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = ((&glob1) as ptr i32) as i32;
        *e0 = rhs;
    }
    return 0;
}
fn adr0adr1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    var e1: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = *e1;
        *e0 = rhs;
    }
    return 0;
}
fn adr0adrreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = p1[((1111111 / 4) as usize)];
        *e0 = rhs;
    }
    return 0;
}
fn adr0adrx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    var e1: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = e1[x1 as usize];
        *e0 = rhs;
    }
    return 0;
}
fn adr0regx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = p1[x1 as usize];
        *e0 = rhs;
    }
    return 0;
}
fn adrreg0reg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = r1;
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrreg0indreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = *p1;
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrreg0imm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = (33 as i32);
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrreg0limm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = ((&glob1) as ptr i32) as i32;
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrreg0adr1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = *e1;
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrreg0adrreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[((1111111 / 4) as usize)];
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrreg0adrx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = e1[x1 as usize];
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrreg0regx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[x1 as usize];
        p0[10000000 as usize] = rhs;
    }
    return 0;
}
fn adrx0reg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = r1;
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn adrx0indreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = *p1;
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn adrx0imm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = (33 as i32);
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn adrx0limm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = ((&glob1) as ptr i32) as i32;
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn adrx0adr1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    var e1: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = *e1;
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn adrx0adrreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = p1[((1111111 / 4) as usize)];
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn adrx0adrx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    var e1: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = e1[x1 as usize];
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn adrx0regx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e0: ptr i32 = null;
    unsafe {
        e0 = (10000000 as usize) as ptr i32;
        rhs = p1[x1 as usize];
        e0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0reg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = r1;
        p0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0indreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = *p1;
        p0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0imm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = (33 as i32);
        p0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0limm1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = ((&glob1) as ptr i32) as i32;
        p0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0adr1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = *e1;
        p0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0adrreg1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[((1111111 / 4) as usize)];
        p0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0adrx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    var e1: ptr i32 = null;
    unsafe {
        e1 = ((11111111 as usize) & ~(alignof(i32) - (1 as usize))) as ptr i32;
        rhs = e1[x1 as usize];
        p0[x0 as usize] = rhs;
    }
    return 0;
}
fn regx0regx1_set(var r0: i32, r1: i32, x0: i32, x1: i32, p0: ptr i32, p1: ptr i32) -> i32 {
    var rhs: i32 = 0;
    unsafe {
        rhs = p1[x1 as usize];
        p0[x0 as usize] = rhs;
    }
    return 0;
}
