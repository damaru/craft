// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/QIcmp.c
// tags: portable c89 needs-cpp
// c-note: type is signed char (c_schar); the reg/indreg/imm/limm/
// c-note: adr/adrreg/adrx/regx macros are expanded by hand. E0/E1
// c-note: are the fixed-address pointers 10000000/11111111 cast in
// c-note: unsafe; limm truncates &glob through i32 to c_schar; the
// c-note: undeclared K&R x0/x1 parameters take the default int type.
var glob0: c_schar = 0;
var glob1: c_schar = 0;
fn reg0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = r0 as i32;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn reg0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = r0 as i32;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn reg0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = r0 as i32;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn reg0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = r0 as i32;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn reg0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = r0 as i32;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn reg0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = r0 as i32;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn reg0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = r0 as i32;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn reg0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = r0 as i32;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn indreg0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = (*p0) as i32;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = 22;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = 22;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = 22;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = 22;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = 22;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = 22;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = 22;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn imm0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = 22;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn limm0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = ((((&glob0) as ptr c_schar) as i32) as c_schar) as i32;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adr0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = (*e0) as i32;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrreg0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[10000000 as usize] as i32;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn adrx0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e0: ptr c_schar = (10000000 as i32) as ptr c_schar;
        var lhs: i32 = e0[x0 as usize] as i32;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0reg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = r1 as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0indreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = (*p1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0imm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = 33;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0limm1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = ((((&glob1) as ptr c_schar) as i32) as c_schar) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0adr1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = (*e1) as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0adrreg1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = p1[(1111111 / 4) as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0adrx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var e1: ptr c_schar = (11111111 as i32) as ptr c_schar;
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = e1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
fn regx0regx1(r0: c_schar, r1: c_schar, x0: i32, x1: i32, p0: ptr c_schar, p1: ptr c_schar) -> i32 {
    unsafe {
        var lhs: i32 = p0[x0 as usize] as i32;
        var rhs: i32 = p1[x1 as usize] as i32;
        if (lhs <= rhs) {
            return 1;
        } else {
            return 0;
        }
    }
}
