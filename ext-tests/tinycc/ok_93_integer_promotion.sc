// source: refs/tinycc/tests/tests2/93_integer_promotion.c
// tags: portable c89 needs-libc
// run:    signed : s.u3
// run:    signed : s.u31
// run:  unsigned : s.u32
// run:    signed : s.ul31
// run:  unsigned : s.ul32
// run:    signed : s.ull31
// run:  unsigned : s.ull32
// run:  unsigned : s.ull33
// run:  unsigned : s.ull64
// run:    signed : s.c
// run:
// run:    signed : (1 ? s.u3 : 1)
// run:    signed : (1 ? s.u31 : 1)
// run:  unsigned : (1 ? s.u32 : 1)
// run:    signed : (1 ? s.ul31 : 1)
// run:  unsigned : (1 ? s.ul32 : 1)
// run:    signed : (1 ? s.ull31 : 1)
// run:  unsigned : (1 ? s.ull32 : 1)
// run:  unsigned : (1 ? s.ull33 : 1)
// run:  unsigned : (1 ? s.ull64 : 1)
// run:    signed : (1 ? s.c : 1)
// run:
// run:    signed : s.u3 << 1
// run:    signed : s.u31 << 1
// run:  unsigned : s.u32 << 1
// run:    signed : s.ul31 << 1
// run:  unsigned : s.ul32 << 1
// run:    signed : s.ull31 << 1
// run:  unsigned : s.ull32 << 1
// run:  unsigned : s.ull33 << 1
// run:  unsigned : s.ull64 << 1
// run:    signed : s.c << 1
// run:
// run:    signed : +s.u3
// run:    signed : +s.u31
// run:  unsigned : +s.u32
// run:    signed : +s.ul31
// run:  unsigned : +s.ul32
// run:    signed : +s.ull31
// run:  unsigned : +s.ull32
// run:  unsigned : +s.ull33
// run:  unsigned : +s.ull64
// run:    signed : +s.c
// run:
// run:    signed : -s.u3
// run:    signed : -s.u31
// run:  unsigned : -s.u32
// run:    signed : -s.ul31
// run:  unsigned : -s.ul32
// run:    signed : -s.ull31
// run:  unsigned : -s.ull32
// run:  unsigned : -s.ull33
// run:  unsigned : -s.ull64
// run:    signed : -s.c
// run:
// run:    signed : ~s.u3
// run:    signed : ~s.u31
// run:  unsigned : ~s.u32
// run:    signed : ~s.ul31
// run:  unsigned : ~s.ul32
// run:    signed : ~s.ull31
// run:  unsigned : ~s.ull32
// run:  unsigned : ~s.ull33
// run:  unsigned : ~s.ull64
// run:    signed : ~s.c
// run:
// run:    signed : !s.u3
// run:    signed : !s.u31
// run:    signed : !s.u32
// run:    signed : !s.ul31
// run:    signed : !s.ul32
// run:    signed : !s.ull31
// run:    signed : !s.ull32
// run:    signed : !s.ull33
// run:    signed : !s.ull64
// run:    signed : !s.c
// run:
// run:  unsigned : +(unsigned)s.u3
// run:  unsigned : -(unsigned)s.u3
// run:  unsigned : ~(unsigned)s.u3
// run:    signed : !(unsigned)s.u3
// c-note: Bit-fields widened to their base integer types (values
// c-note: are all 1). Each field is converted to its C promoted
// c-note: type explicitly: width<=31 (and uchar) promote to i32,
// c-note: 32-bit unsigned fields to c_uint, ull33/ull64 stay
// c-note: c_ulonglong. The promote macro expands to prom_i/u32/u64
// c-note: calls computing (v-100)<0 in the promoted type; unary +
// c-note: is the identity (unary plus is not written).
use io = cinclude("stdio.h");
struct prom_s { u3: c_uint, u31: c_uint, u32: c_uint, ul31: c_ulong, ul32: c_ulong, ull31: c_ulonglong, ull32: c_ulonglong, ull33: c_ulonglong, ull64: c_ulonglong, c: c_uchar }
fn prom_i(v: i32, label: str) -> void {
    var pre: str = "  ";
    if (!((v - 100) < 0)) {
        pre = "un";
    }
    io.printf(" %ssigned : %s\n", pre, label);
}
fn prom_u32(v: c_uint, label: str) -> void {
    var pre: str = "  ";
    if (!((v - (100 as c_uint)) < (0 as c_uint))) {
        pre = "un";
    }
    io.printf(" %ssigned : %s\n", pre, label);
}
fn prom_u64(v: c_ulonglong, label: str) -> void {
    var pre: str = "  ";
    if (!((v - (100 as c_ulonglong)) < (0 as c_ulonglong))) {
        pre = "un";
    }
    io.printf(" %ssigned : %s\n", pre, label);
}
fn main() -> i32 {
    var s_val: prom_s = prom_s { u3: 1 as c_uint, u31: 1 as c_uint, u32: 1 as c_uint, ul31: 1 as c_ulong, ul32: 1 as c_ulong, ull31: 1 as c_ulonglong, ull32: 1 as c_ulonglong, ull33: 1 as c_ulonglong, ull64: 1 as c_ulonglong, c: 1 as c_uchar };
    prom_i((s_val.u3 as i32), "s.u3");
    prom_i((s_val.u31 as i32), "s.u31");
    prom_u32((s_val.u32 as c_uint), "s.u32");
    prom_i((s_val.ul31 as i32), "s.ul31");
    prom_u32((s_val.ul32 as c_uint), "s.ul32");
    prom_i((s_val.ull31 as i32), "s.ull31");
    prom_u32((s_val.ull32 as c_uint), "s.ull32");
    prom_u64((s_val.ull33 as c_ulonglong), "s.ull33");
    prom_u64((s_val.ull64 as c_ulonglong), "s.ull64");
    prom_i((s_val.c as i32), "s.c");
    io.printf("\n");
    prom_i((s_val.u3 as i32), "(1 ? s.u3 : 1)");
    prom_i((s_val.u31 as i32), "(1 ? s.u31 : 1)");
    prom_u32((s_val.u32 as c_uint), "(1 ? s.u32 : 1)");
    prom_i((s_val.ul31 as i32), "(1 ? s.ul31 : 1)");
    prom_u32((s_val.ul32 as c_uint), "(1 ? s.ul32 : 1)");
    prom_i((s_val.ull31 as i32), "(1 ? s.ull31 : 1)");
    prom_u32((s_val.ull32 as c_uint), "(1 ? s.ull32 : 1)");
    prom_u64((s_val.ull33 as c_ulonglong), "(1 ? s.ull33 : 1)");
    prom_u64((s_val.ull64 as c_ulonglong), "(1 ? s.ull64 : 1)");
    prom_i((s_val.c as i32), "(1 ? s.c : 1)");
    io.printf("\n");
    prom_i(((s_val.u3 as i32) << 1), "s.u3 << 1");
    prom_i(((s_val.u31 as i32) << 1), "s.u31 << 1");
    prom_u32(((s_val.u32 as c_uint) << (1 as c_uint)), "s.u32 << 1");
    prom_i(((s_val.ul31 as i32) << 1), "s.ul31 << 1");
    prom_u32(((s_val.ul32 as c_uint) << (1 as c_uint)), "s.ul32 << 1");
    prom_i(((s_val.ull31 as i32) << 1), "s.ull31 << 1");
    prom_u32(((s_val.ull32 as c_uint) << (1 as c_uint)), "s.ull32 << 1");
    prom_u64(((s_val.ull33 as c_ulonglong) << (1 as c_ulonglong)), "s.ull33 << 1");
    prom_u64(((s_val.ull64 as c_ulonglong) << (1 as c_ulonglong)), "s.ull64 << 1");
    prom_i(((s_val.c as i32) << 1), "s.c << 1");
    io.printf("\n");
    prom_i((s_val.u3 as i32), "+s.u3");
    prom_i((s_val.u31 as i32), "+s.u31");
    prom_u32((s_val.u32 as c_uint), "+s.u32");
    prom_i((s_val.ul31 as i32), "+s.ul31");
    prom_u32((s_val.ul32 as c_uint), "+s.ul32");
    prom_i((s_val.ull31 as i32), "+s.ull31");
    prom_u32((s_val.ull32 as c_uint), "+s.ull32");
    prom_u64((s_val.ull33 as c_ulonglong), "+s.ull33");
    prom_u64((s_val.ull64 as c_ulonglong), "+s.ull64");
    prom_i((s_val.c as i32), "+s.c");
    io.printf("\n");
    prom_i((0 - (s_val.u3 as i32)), "-s.u3");
    prom_i((0 - (s_val.u31 as i32)), "-s.u31");
    prom_u32(((0 as c_uint) - (s_val.u32 as c_uint)), "-s.u32");
    prom_i((0 - (s_val.ul31 as i32)), "-s.ul31");
    prom_u32(((0 as c_uint) - (s_val.ul32 as c_uint)), "-s.ul32");
    prom_i((0 - (s_val.ull31 as i32)), "-s.ull31");
    prom_u32(((0 as c_uint) - (s_val.ull32 as c_uint)), "-s.ull32");
    prom_u64(((0 as c_ulonglong) - (s_val.ull33 as c_ulonglong)), "-s.ull33");
    prom_u64(((0 as c_ulonglong) - (s_val.ull64 as c_ulonglong)), "-s.ull64");
    prom_i((0 - (s_val.c as i32)), "-s.c");
    io.printf("\n");
    prom_i((~(s_val.u3 as i32)), "~s.u3");
    prom_i((~(s_val.u31 as i32)), "~s.u31");
    prom_u32((~(s_val.u32 as c_uint)), "~s.u32");
    prom_i((~(s_val.ul31 as i32)), "~s.ul31");
    prom_u32((~(s_val.ul32 as c_uint)), "~s.ul32");
    prom_i((~(s_val.ull31 as i32)), "~s.ull31");
    prom_u32((~(s_val.ull32 as c_uint)), "~s.ull32");
    prom_u64((~(s_val.ull33 as c_ulonglong)), "~s.ull33");
    prom_u64((~(s_val.ull64 as c_ulonglong)), "~s.ull64");
    prom_i((~(s_val.c as i32)), "~s.c");
    io.printf("\n");
    prom_i(((s_val.u3 as i32) == 0) as i32, "!s.u3");
    prom_i(((s_val.u31 as i32) == 0) as i32, "!s.u31");
    prom_i(((s_val.u32 as c_uint) == (0 as c_uint)) as i32, "!s.u32");
    prom_i(((s_val.ul31 as i32) == 0) as i32, "!s.ul31");
    prom_i(((s_val.ul32 as c_uint) == (0 as c_uint)) as i32, "!s.ul32");
    prom_i(((s_val.ull31 as i32) == 0) as i32, "!s.ull31");
    prom_i(((s_val.ull32 as c_uint) == (0 as c_uint)) as i32, "!s.ull32");
    prom_i(((s_val.ull33 as c_ulonglong) == (0 as c_ulonglong)) as i32, "!s.ull33");
    prom_i(((s_val.ull64 as c_ulonglong) == (0 as c_ulonglong)) as i32, "!s.ull64");
    prom_i(((s_val.c as i32) == 0) as i32, "!s.c");
    io.printf("\n");
    prom_u32((s_val.u3 as c_uint), "+(unsigned)s.u3");
    prom_u32(((0 as c_uint) - (s_val.u3 as c_uint)), "-(unsigned)s.u3");
    prom_u32((~(s_val.u3 as c_uint)), "~(unsigned)s.u3");
    prom_i(((s_val.u3 as c_uint) == (0 as c_uint)) as i32, "!(unsigned)s.u3");
    return 0;
}
