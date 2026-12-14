// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-stdc-bit-functions.c
// tags: sema c23
// review: ok
// c-note: upstream is a ~600-line -verify file of _Static_asserts over all
// 14 stdc bit builtins at widths 8/16/32/64, 37-bit _BitInt and __int128,
// plus error sections rejecting bool/enum/signed/float arguments. SafeC
// has no _BitInt, __int128, or stdc builtins, and c_uint literals above
// the compiler's small limit are E313, so each builtin becomes a helper
// on c_ulonglong taking an explicit width (the value is masked to the
// width first, which is exactly the truncation the C file's width and
// typed-variant sections exercise). main() below checks representative
// assertions from every C section: per-builtin basics, the 64-bit and
// alternating/nibble patterns, truncation to 8 bits, and the typed
// variants, with the widths the C file's ULONG_WIDTH resolves to on
// this target (64). Error sections are dropped: an ok_ test must check
// clean and the helpers take unsigned integers by construction. main is
// added for run mode; the C test is -fsyntax-only.
fn mask_w(v: c_ulonglong, w: i32) -> c_ulonglong {
    var m: c_ulonglong = 0;
    if (w == 64) { return v; }
    var i: i32 = 0;
    while (i < w) {
        m = (m << 1) | 1;
        i += 1;
    }
    return v & m;
}

fn bit_at(v: c_ulonglong, i: i32) -> i32 {
    var s: c_ulonglong = v >> i;
    var b: c_ulonglong = s & 1;
    return b as i32;
}

fn lz(v: c_ulonglong, w: i32) -> i32 {
    var x: c_ulonglong = mask_w(v, w);
    var n: i32 = 0;
    var i: i32 = w - 1;
    while (i >= 0) {
        if (bit_at(x, i) == 1) { return n; }
        n += 1;
        i -= 1;
    }
    return n;
}

fn lo(v: c_ulonglong, w: i32) -> i32 {
    var x: c_ulonglong = mask_w(v, w);
    var n: i32 = 0;
    var i: i32 = w - 1;
    while (i >= 0) {
        if (bit_at(x, i) == 0) { return n; }
        n += 1;
        i -= 1;
    }
    return n;
}

fn tz(v: c_ulonglong, w: i32) -> i32 {
    var x: c_ulonglong = mask_w(v, w);
    var n: i32 = 0;
    var i: i32 = 0;
    while (i < w) {
        if (bit_at(x, i) == 1) { return n; }
        n += 1;
        i += 1;
    }
    return n;
}

fn to(v: c_ulonglong, w: i32) -> i32 {
    var x: c_ulonglong = mask_w(v, w);
    var n: i32 = 0;
    var i: i32 = 0;
    while (i < w) {
        if (bit_at(x, i) == 0) { return n; }
        n += 1;
        i += 1;
    }
    return n;
}

fn flz(v: c_ulonglong, w: i32) -> i32 {
    var n: i32 = lo(v, w);
    if (n >= w) { return 0; }
    return n + 1;
}

fn flo(v: c_ulonglong, w: i32) -> i32 {
    var x: c_ulonglong = mask_w(v, w);
    var n: i32 = lz(x, w) + 1;
    if (x == 0) { return 0; }
    if (n > w) { return 0; }
    return n;
}

fn ftz(v: c_ulonglong, w: i32) -> i32 {
    var n: i32 = to(v, w);
    if (n >= w) { return 0; }
    return n + 1;
}

fn fto(v: c_ulonglong, w: i32) -> i32 {
    var x: c_ulonglong = mask_w(v, w);
    if (x == 0) { return 0; }
    return tz(x, w) + 1;
}

fn cz(v: c_ulonglong, w: i32) -> i32 {
    return w - co(v, w);
}

fn co(v: c_ulonglong, w: i32) -> i32 {
    var x: c_ulonglong = mask_w(v, w);
    var n: i32 = 0;
    var i: i32 = 0;
    while (i < w) {
        n += bit_at(x, i);
        i += 1;
    }
    return n;
}

fn has1(v: c_ulonglong, w: i32) -> i32 {
    if (co(v, w) == 1) { return 1; }
    return 0;
}

fn bw(v: c_ulonglong, w: i32) -> i32 {
    if (mask_w(v, w) == 0) { return 0; }
    return w - lz(v, w);
}

fn bf(v: c_ulonglong, w: i32) -> c_ulonglong {
    var x: c_ulonglong = mask_w(v, w);
    if (x == 0) { return 0; }
    var p: i32 = w - 1 - lz(x, w);
    var r: c_ulonglong = 1;
    var i: i32 = 0;
    while (i < p) {
        r = r << 1;
        i += 1;
    }
    return r;
}

fn bc(v: c_ulonglong, w: i32) -> c_ulonglong {
    var x: c_ulonglong = mask_w(v, w);
    if (x == 0) { return 1; }
    var f: c_ulonglong = bf(x, w);
    if (f == x) { return x; }
    if (w - lz(x, w) >= w) { return 0; }
    var r: c_ulonglong = f << 1;
    return mask_w(r, w);
}

fn chk(v: i32, want: i32) -> i32 {
    if (v != want) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var all: c_ulonglong = 18446744073709551615;
    var zero: c_ulonglong = 0;
    var one: c_ulonglong = 1;
    var ff8: c_ulonglong = 255;
    bad += chk(lz(0, 8), 8);
    bad += chk(lz(1, 8), 7);
    bad += chk(lz(128, 8), 0);
    bad += chk(lz(0, 16), 16);
    bad += chk(lz(1, 16), 15);
    bad += chk(lz(32768, 16), 0);
    bad += chk(lz(0, 32), 32);
    bad += chk(lz(1, 32), 31);
    bad += chk(lz(2147483648, 32), 0);
    bad += chk(lz(0, 64), 64);
    bad += chk(lz(1, 64), 63);
    bad += chk(lz(9223372036854775808, 64), 0);
    bad += chk(lo(0, 8), 0);
    bad += chk(lo(255, 8), 8);
    bad += chk(lo(240, 8), 4);
    bad += chk(lo(0, 64), 0);
    bad += chk(lo(all, 64), 64);
    bad += chk(tz(0, 8), 8);
    bad += chk(tz(1, 8), 0);
    bad += chk(tz(128, 8), 7);
    bad += chk(tz(0, 32), 32);
    bad += chk(tz(2147483648, 32), 31);
    bad += chk(tz(9223372036854775808, 64), 63);
    bad += chk(to(0, 8), 0);
    bad += chk(to(255, 8), 8);
    bad += chk(to(15, 8), 4);
    bad += chk(to(1, 32), 1);
    bad += chk(to(all, 64), 64);
    bad += chk(flz(0, 8), 1);
    bad += chk(flz(255, 8), 0);
    bad += chk(flz(240, 8), 5);
    bad += chk(flz(128, 8), 2);
    bad += chk(flz(all, 64), 0);
    bad += chk(flo(0, 8), 0);
    bad += chk(flo(128, 8), 1);
    bad += chk(flo(1, 8), 8);
    bad += chk(flo(15, 8), 5);
    bad += chk(flo(1, 64), 64);
    bad += chk(ftz(0, 8), 1);
    bad += chk(ftz(255, 8), 0);
    bad += chk(ftz(15, 8), 5);
    bad += chk(ftz(1, 8), 2);
    bad += chk(ftz(all, 64), 0);
    bad += chk(fto(0, 8), 0);
    bad += chk(fto(1, 8), 1);
    bad += chk(fto(128, 8), 8);
    bad += chk(fto(240, 8), 5);
    bad += chk(fto(9223372036854775808, 64), 64);
    bad += chk(co(0, 32), 0);
    bad += chk(co(1431655765, 32), 16);
    bad += chk(co(2863311530, 32), 16);
    bad += chk(co(all, 64), 64);
    bad += chk(cz(0, 32), 32);
    bad += chk(cz(all, 32), 0);
    bad += chk(has1(16, 32), 1);
    bad += chk(has1(0, 32), 0);
    bad += chk(has1(3, 32), 0);
    bad += chk(bw(16, 32), 5);
    bad += chk(bw(0, 32), 0);
    bad += chk(bw(all, 32), 32);
    bad += chk(bw(1431655765, 32), 31);
    bad += chk(bw(2863311530, 32), 32);
    if (bf(31, 32) != 16) { bad += 1; }
    if (bc(17, 32) != 32) { bad += 1; }
    if (bf(1431655765, 32) != 1073741824) { bad += 1; }
    if (bf(2863311530, 32) != 2147483648) { bad += 1; }
    if (bc(1431655765, 32) != 2147483648) { bad += 1; }
    if (bc(2863311530, 32) != 0) { bad += 1; }
    bad += chk(lz(9223372036854775808, 8), 8);
    bad += chk(lo(all, 8), 8);
    bad += chk(tz(9223372036854775808, 8), 8);
    bad += chk(co(all, 8), 8);
    bad += chk(flz(all, 8), 0);
    bad += chk(flo(1, 8) + 7, 15);
    bad += chk(has1(128, 8), 1);
    bad += chk(bw(all, 8), 8);
    if (bf(128, 8) != 128) { bad += 1; }
    if (bc(127, 8) != 128) { bad += 1; }
    if (bf(0, 64) != 0) { bad += 1; }
    if (bc(0, 64) != 1) { bad += 1; }
    if (bc(3, 64) != 4) { bad += 1; }
    if (zero != 0) { bad += 1; }
    if (one != 1) { bad += 1; }
    if (ff8 != 255) { bad += 1; }
    return bad;
}
