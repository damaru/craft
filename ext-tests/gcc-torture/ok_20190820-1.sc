// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20190820-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: typedefs become type aliases (u16/s32/u32/s64/u64, _Bool bool is
// c-note: the SafeC bool); __attribute__((noipa)) dropped; the packed
// c-note: bit-field struct printf_spec becomes plain fields (field type
// c-note: renamed typ because type is reserved; values used fit the C
// c-note: widths); *((u16*)buf) stores are pointer casts in unsafe; the
// c-note: do-while in number becomes while true with a break test and
// c-note: sizeof(num) tmp becomes [24]c_char (3 * sizeof(c_ulonglong));
// c-note: i = put_dec(tmp, num) - tmp uses usize casts (ptr subtraction
// c-note: is not defined); param ptr renamed ptrv because ptr is reserved;
// c-note: __builtin_abort becomes abort(); hex_asc_upper reads are
// c-note: in unsafe (var global); uninitialized sign/locase
// c-note: locals are zero-initialized.
extern "C" {
    fn abort() -> void;
}
type u16v = c_ushort;
type u32v = c_uint;
type u64v = c_ulonglong;
var hex_asc_upper: [16]c_char = [0, ..];
var decpair: [100]u16v = [0, ..];
struct PrintfSpec { typ: c_uint, field_width: i32, flags: c_uint, base: c_uint, precision: i32 }
fn put_dec_full4(var buf: ptr c_char, r: c_uint) -> void {
    unsafe {
        var q: c_uint = (r * (0x147b as c_uint)) >> (19 as c_uint);
        var p1: ptr u16v = buf as ptr u16v;
        *p1 = decpair[(r - (100 as c_uint) * q) as usize];
        buf = buf + 2;
        var p2: ptr u16v = buf as ptr u16v;
        *p2 = decpair[q as usize];
    }
}
fn put_dec_helper4(buf: ptr c_char, x: u32v) -> u32v {
    var mul: u64v = 0x346dc5d7;
    var q: u64v = ((x as u64v) * mul) >> (43 as u64v);
    var qv: u32v = q as u32v;
    put_dec_full4(buf, x - qv * (10000 as u32v));
    return qv;
}
fn put_dec(buf: ptr c_char, n: u64v) -> ptr c_char {
    var d1: u32v = ((n as u32v) >> (16 as u32v));
    var h: u32v = (n >> (32 as u64v)) as u32v;
    var d2: u32v = h & (0xffff as u32v);
    var d3: u32v = h >> (16 as u32v);
    var q: u32v = (656 as u32v) * d3 + (7296 as u32v) * d2 + (5536 as u32v) * d1 + ((n as u32v) & (0xffff as u32v));
    q = put_dec_helper4(buf, q);
    q = q + ((7671 as u32v) * d3 + (9496 as u32v) * d2 + (6 as u32v) * d1);
    unsafe {
        var bp: ptr c_char = buf + 4;
        q = put_dec_helper4(bp, q);
    }
    q = q + ((4749 as u32v) * d3 + (42 as u32v) * d2);
    unsafe {
        var bp2: ptr c_char = buf + 8;
        q = put_dec_helper4(bp2, q);
    }
    return buf;
}
fn number(buf: ptr c_char, end: ptr c_char, var num: u64v, spec: PrintfSpec) -> ptr c_char {
    var tmp: [24]c_char = [0, ..];
    var sign: c_char = 0;
    var locase: c_char = 0;
    var need_pfx: bool = (((spec.flags & (64 as c_uint)) != 0) && (spec.base != (10 as c_uint)));
    var i2: i32 = 0;
    var is_zero: bool = num == 0;
    var field_width: i32 = spec.field_width;
    var precision: i32 = spec.precision;
    if (num < (spec.base as u64v)) {
        var hv0: c_char = 0;
        unsafe {
            hv0 = hex_asc_upper[num as usize];
        }
        tmp[i2] = (hv0 | locase);
        i2 += 1;
    } else if (spec.base != (10 as c_uint)) {
        var mask: i32 = (spec.base as i32) - 1;
        var shift: i32 = 3;
        if (spec.base == (16 as c_uint)) {
            shift = 4;
        } else {
            abort();
        }
        while (true) {
            var hv: c_char = 0;
            unsafe {
                hv = hex_asc_upper[(((num as c_uchar) as i32) & mask) as usize];
            }
            tmp[i2] = (hv | locase);
            i2 += 1;
            num = num >> (shift as u64v);
            if (num == 0) {
                break;
            }
        }
    } else {
        unsafe {
            var tp: ptr c_char = (&tmp[0]) as ptr c_char;
            var rp: ptr c_char = put_dec(tp, num);
            i2 = (((rp as usize) - (tp as usize)) as i32);
        }
    }
    return buf;
}
fn pointer_string(buf: ptr c_char, end: ptr c_char, ptrv: ptr void, var spec: PrintfSpec) -> ptr c_char {
    spec.base = 16;
    spec.flags = 0;
    return number(buf, end, 100, spec);
}
fn main() -> i32 {
    var spec: PrintfSpec = PrintfSpec { typ: 0, field_width: 0, flags: 0, base: 0, precision: 0 };
    var s: ptr c_char = pointer_string(null, null, null, spec);
    return 0;
}
