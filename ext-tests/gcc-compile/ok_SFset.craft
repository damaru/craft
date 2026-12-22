// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/SFset.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: type is float (f32); the reg/indreg/adr/adrreg/adrx/
// c-note: regx and reg/indreg/imm/limm/adr/adrreg/adrx/regx macros
// c-note: are expanded by hand. E0 is the fixed-address pointer
// c-note: 10000000 cast in unsafe; E1 aligns 11111111 down to a
// c-note: multiple of alignof(f32) = 4, folded to 11111108; limm1
// c-note: converts &glob1 through i32 to f32; the undeclared K&R
// c-note: x0/x1 take the default int type. Implicit int returns
// c-note: fall off with 0; r0 is a var parameter when it is the
// c-note: assignment target.
var glob0: i32 = 0;
var glob1: i32 = 0;
fn reg0reg1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        r0 = r1;
    }
    return 0;
}
fn reg0indreg1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        r0 = *p1;
    }
    return 0;
}
fn reg0imm1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        r0 = 33.0;
    }
    return 0;
}
fn reg0limm1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        r0 = (((&glob1) as ptr i32) as i32) as f32;
    }
    return 0;
}
fn reg0adr1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        r0 = *e1;
    }
    return 0;
}
fn reg0adrreg1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        r0 = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn reg0adrx1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        r0 = e1[x1 as usize];
    }
    return 0;
}
fn reg0regx1_set(var r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        r0 = p1[x1 as usize];
    }
    return 0;
}
fn indreg0reg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        *p0 = r1;
    }
    return 0;
}
fn indreg0indreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        *p0 = *p1;
    }
    return 0;
}
fn indreg0imm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        *p0 = 33.0;
    }
    return 0;
}
fn indreg0limm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        *p0 = (((&glob1) as ptr i32) as i32) as f32;
    }
    return 0;
}
fn indreg0adr1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        *p0 = *e1;
    }
    return 0;
}
fn indreg0adrreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        *p0 = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn indreg0adrx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        *p0 = e1[x1 as usize];
    }
    return 0;
}
fn indreg0regx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        *p0 = p1[x1 as usize];
    }
    return 0;
}
fn adr0reg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        *e0 = r1;
    }
    return 0;
}
fn adr0indreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        *e0 = *p1;
    }
    return 0;
}
fn adr0imm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        *e0 = 33.0;
    }
    return 0;
}
fn adr0limm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        *e0 = (((&glob1) as ptr i32) as i32) as f32;
    }
    return 0;
}
fn adr0adr1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        *e0 = *e1;
    }
    return 0;
}
fn adr0adrreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        *e0 = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn adr0adrx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        *e0 = e1[x1 as usize];
    }
    return 0;
}
fn adr0regx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        *e0 = p1[x1 as usize];
    }
    return 0;
}
fn adrreg0reg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[10000000 as usize] = r1;
    }
    return 0;
}
fn adrreg0indreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[10000000 as usize] = *p1;
    }
    return 0;
}
fn adrreg0imm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[10000000 as usize] = 33.0;
    }
    return 0;
}
fn adrreg0limm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[10000000 as usize] = (((&glob1) as ptr i32) as i32) as f32;
    }
    return 0;
}
fn adrreg0adr1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        p0[10000000 as usize] = *e1;
    }
    return 0;
}
fn adrreg0adrreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[10000000 as usize] = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn adrreg0adrx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        p0[10000000 as usize] = e1[x1 as usize];
    }
    return 0;
}
fn adrreg0regx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[10000000 as usize] = p1[x1 as usize];
    }
    return 0;
}
fn adrx0reg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        e0[x0 as usize] = r1;
    }
    return 0;
}
fn adrx0indreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        e0[x0 as usize] = *p1;
    }
    return 0;
}
fn adrx0imm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        e0[x0 as usize] = 33.0;
    }
    return 0;
}
fn adrx0limm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        e0[x0 as usize] = (((&glob1) as ptr i32) as i32) as f32;
    }
    return 0;
}
fn adrx0adr1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        e0[x0 as usize] = *e1;
    }
    return 0;
}
fn adrx0adrreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        e0[x0 as usize] = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn adrx0adrx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        e0[x0 as usize] = e1[x1 as usize];
    }
    return 0;
}
fn adrx0regx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e0: ptr f32 = (10000000 as i32) as ptr f32;
        e0[x0 as usize] = p1[x1 as usize];
    }
    return 0;
}
fn regx0reg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[x0 as usize] = r1;
    }
    return 0;
}
fn regx0indreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[x0 as usize] = *p1;
    }
    return 0;
}
fn regx0imm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[x0 as usize] = 33.0;
    }
    return 0;
}
fn regx0limm1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[x0 as usize] = (((&glob1) as ptr i32) as i32) as f32;
    }
    return 0;
}
fn regx0adr1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        p0[x0 as usize] = *e1;
    }
    return 0;
}
fn regx0adrreg1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[x0 as usize] = p1[(1111111 / 4) as usize];
    }
    return 0;
}
fn regx0adrx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        var e1: ptr f32 = (11111108 as i32) as ptr f32;
        p0[x0 as usize] = e1[x1 as usize];
    }
    return 0;
}
fn regx0regx1_set(r0: f32, r1: f32, x0: i32, x1: i32, p0: ptr f32, p1: ptr f32) -> i32 {
    unsafe {
        p0[x0 as usize] = p1[x1 as usize];
    }
    return 0;
}
