// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040703-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: PART_PRECISION is sizeof(unsigned int)*8 resolved to 32;
// c-note: typedef struct cpp_num/cpp_num_part merge into the struct and
// c-note: a c_uint type alias. num_zerop/num_eq macros become helper
// c-note: fns returning i32; bool assignments to overflow become if
// c-note: expressions; comma assignments are sequenced. The globals
// c-note: precision/n/num are never written, so they are const.
type cpp_num_part = c_uint;
struct cpp_num { high: c_uint, low: c_uint, unsignedp: i32, overflow: i32 }
const PART_PRECISION: c_uint = 32 as c_uint;
const gprec: c_uint = 64 as c_uint;
const gn: c_uint = 16 as c_uint;
const gnum: cpp_num = cpp_num { high: 0 as c_uint, low: 3 as c_uint, unsignedp: 0, overflow: 0 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn num_positive(num: cpp_num, var precision: c_uint) -> i32 {
    if (precision > PART_PRECISION) {
        precision -= PART_PRECISION;
        return if ((num.high & (((1 as cpp_num_part) << (precision - (1 as c_uint))) as cpp_num_part)) == (0 as cpp_num_part)) { 1 } else { 0 };
    }
    return if ((num.low & (((1 as cpp_num_part) << (precision - (1 as c_uint))) as cpp_num_part)) == (0 as cpp_num_part)) { 1 } else { 0 };
}
fn num_trim(var num: cpp_num, precision: c_uint) -> cpp_num {
    if (precision > PART_PRECISION) {
        var p2: c_uint = precision - PART_PRECISION;
        if (p2 < PART_PRECISION) {
            num.high &= (((1 as cpp_num_part) << p2) - (1 as cpp_num_part));
        }
    } else {
        if (precision < PART_PRECISION) {
            num.low &= (((1 as cpp_num_part) << precision) - (1 as cpp_num_part));
        }
        num.high = 0 as cpp_num_part;
    }
    return num;
}
fn num_rshift(var num: cpp_num, precision: c_uint, n: c_uint) -> cpp_num {
    var sign_mask: cpp_num_part = 0 as cpp_num_part;
    var xv: i32 = num_positive(num, precision);
    var nn: c_uint = n;
    if (num.unsignedp != 0 || xv != 0) {
        sign_mask = 0 as cpp_num_part;
    } else {
        sign_mask = ~(0 as cpp_num_part);
    }
    if (nn >= precision) {
        num.high = sign_mask;
        num.low = sign_mask;
    } else {
        if (precision < PART_PRECISION) {
            num.high = sign_mask;
            num.low |= sign_mask << precision;
        } else {
            if (precision < (2 as c_uint) * PART_PRECISION) {
                num.high |= sign_mask << (precision - PART_PRECISION);
            }
        }
        if (nn >= PART_PRECISION) {
            nn -= PART_PRECISION;
            num.low = num.high;
            num.high = sign_mask;
        }
        if (nn != (0 as c_uint)) {
            num.low = (num.low >> nn) | (num.high << (PART_PRECISION - nn));
            num.high = (num.high >> nn) | (sign_mask << (PART_PRECISION - nn));
        }
    }
    num = num_trim(num, precision);
    num.overflow = 0;
    return num;
}
fn num_zerop(num: cpp_num) -> i32 {
    return if ((num.low | num.high) == (0 as cpp_num_part)) { 1 } else { 0 };
}
fn num_eq(a: cpp_num, b: cpp_num) -> i32 {
    return if (a.low == b.low && a.high == b.high) { 1 } else { 0 };
}
fn num_lshift(var num: cpp_num, precision: c_uint, n: c_uint) -> cpp_num {
    if (n >= precision) {
        num.overflow = if (num.unsignedp == 0 && num_zerop(num) == 0) { 1 } else { 0 };
        num.high = 0 as cpp_num_part;
        num.low = 0 as cpp_num_part;
    } else {
        var orig: cpp_num = num;
        var m: c_uint = n;
        if (m >= PART_PRECISION) {
            m -= PART_PRECISION;
            num.high = num.low;
            num.low = 0 as cpp_num_part;
        }
        if (m != (0 as c_uint)) {
            num.high = (num.high << m) | (num.low >> (PART_PRECISION - m));
            num.low <<= m;
        }
        num = num_trim(num, precision);
        if (num.unsignedp != 0) {
            num.overflow = 0;
        } else {
            var maybe_orig: cpp_num = num_rshift(num, precision, n);
            num.overflow = if (num_eq(orig, maybe_orig) == 0) { 1 } else { 0 };
        }
    }
    return num;
}
fn main() -> i32 {
    var res: cpp_num = num_lshift(gnum, gprec, gn);
    if (res.low != ((3 as c_uint) << 16)) {
        abort();
    }
    if (res.high != (0 as c_uint)) {
        abort();
    }
    if (res.overflow != 0) {
        abort();
    }
    exit(0);
    return 0;
}
