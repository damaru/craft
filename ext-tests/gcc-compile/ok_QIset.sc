// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/QIset.c
// tags: portable c89 needs-cpp
// c-note: type is char (c_char); the reg/indreg/adr/adrreg/adrx/
// c-note: regx and reg/indreg/imm/limm/adr/adrreg/adrx/regx macros
// c-note: are expanded by hand. E0/E1 are the fixed-address pointers
// c-note: 10000000/11111111 cast in unsafe; limm1 truncates &glob1
// c-note: through i32 to c_char; the undeclared K&R x0/x1 take the
// c-note: default int type. Implicit int returns fall off with 0;
// c-note: r0 is a var parameter when it is the assignment target.
var glob0: i32 = 0;
var glob1: i32 = 0;
fn reg0reg1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        r0 = r1;
    }
    return 0;
}
fn reg0indreg1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        r0 = *p1;
    }
    return 0;
}
fn reg0imm1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        r0 = 33 as c_char;
    }
    return 0;
}
fn reg0limm1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        r0 = (((&glob1) as ptr i32) as i32) as c_char;
    }
    return 0;
}
fn reg0adr1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        r0 = *e1;
    }
    return 0;
}
fn reg0adrreg1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        r0 = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn reg0adrx1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        r0 = e1[x1 as usize];
    }
    return 0;
}
fn reg0regx1_set(var r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        r0 = p1[x1 as usize];
    }
    return 0;
}
fn indreg0reg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        *p0 = r1;
    }
    return 0;
}
fn indreg0indreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        *p0 = *p1;
    }
    return 0;
}
fn indreg0imm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        *p0 = 33 as c_char;
    }
    return 0;
}
fn indreg0limm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        *p0 = (((&glob1) as ptr i32) as i32) as c_char;
    }
    return 0;
}
fn indreg0adr1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        *p0 = *e1;
    }
    return 0;
}
fn indreg0adrreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        *p0 = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn indreg0adrx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        *p0 = e1[x1 as usize];
    }
    return 0;
}
fn indreg0regx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        *p0 = p1[x1 as usize];
    }
    return 0;
}
fn adr0reg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        *e0 = r1;
    }
    return 0;
}
fn adr0indreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        *e0 = *p1;
    }
    return 0;
}
fn adr0imm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        *e0 = 33 as c_char;
    }
    return 0;
}
fn adr0limm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        *e0 = (((&glob1) as ptr i32) as i32) as c_char;
    }
    return 0;
}
fn adr0adr1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        *e0 = *e1;
    }
    return 0;
}
fn adr0adrreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        *e0 = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn adr0adrx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        *e0 = e1[x1 as usize];
    }
    return 0;
}
fn adr0regx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        *e0 = p1[x1 as usize];
    }
    return 0;
}
fn adrreg0reg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[10000000 as usize] = r1;
    }
    return 0;
}
fn adrreg0indreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[10000000 as usize] = *p1;
    }
    return 0;
}
fn adrreg0imm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[10000000 as usize] = 33 as c_char;
    }
    return 0;
}
fn adrreg0limm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[10000000 as usize] = (((&glob1) as ptr i32) as i32) as c_char;
    }
    return 0;
}
fn adrreg0adr1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        p0[10000000 as usize] = *e1;
    }
    return 0;
}
fn adrreg0adrreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[10000000 as usize] = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn adrreg0adrx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        p0[10000000 as usize] = e1[x1 as usize];
    }
    return 0;
}
fn adrreg0regx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[10000000 as usize] = p1[x1 as usize];
    }
    return 0;
}
fn adrx0reg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        e0[x0 as usize] = r1;
    }
    return 0;
}
fn adrx0indreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        e0[x0 as usize] = *p1;
    }
    return 0;
}
fn adrx0imm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        e0[x0 as usize] = 33 as c_char;
    }
    return 0;
}
fn adrx0limm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        e0[x0 as usize] = (((&glob1) as ptr i32) as i32) as c_char;
    }
    return 0;
}
fn adrx0adr1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        e0[x0 as usize] = *e1;
    }
    return 0;
}
fn adrx0adrreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        e0[x0 as usize] = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn adrx0adrx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        e0[x0 as usize] = e1[x1 as usize];
    }
    return 0;
}
fn adrx0regx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e0: ptr c_char = (10000000 as i32) as ptr c_char;
        e0[x0 as usize] = p1[x1 as usize];
    }
    return 0;
}
fn regx0reg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[x0 as usize] = r1;
    }
    return 0;
}
fn regx0indreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[x0 as usize] = *p1;
    }
    return 0;
}
fn regx0imm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[x0 as usize] = 33 as c_char;
    }
    return 0;
}
fn regx0limm1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[x0 as usize] = (((&glob1) as ptr i32) as i32) as c_char;
    }
    return 0;
}
fn regx0adr1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        p0[x0 as usize] = *e1;
    }
    return 0;
}
fn regx0adrreg1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[x0 as usize] = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn regx0adrx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        var e1: ptr c_char = (11111111 as i32) as ptr c_char;
        p0[x0 as usize] = e1[x1 as usize];
    }
    return 0;
}
fn regx0regx1_set(r0: c_char, r1: c_char, x0: i32, x1: i32, p0: ptr c_char, p1: ptr c_char) -> i32 {
    unsafe {
        p0[x0 as usize] = p1[x1 as usize];
    }
    return 0;
}
