// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-stdc-memreverse8.c
// tags: sema c23
// review: ok
// c-note: upstream is an 84-line -verify file: pointer-type diagnostics
// for __builtin_stdc_memreverse8(count, ptr) (null, incompatible pointer
// types, qualifier warnings) and value _Static_asserts for the typed
// stdc_memreverse8u8/u16/u32/u64 variants. SafeC pointers do not lower
// and there is no stdc_memreverse8 builtin, so the pointer sections are
// dropped (an ok_ test must check clean) and each typed variant becomes
// a helper on c_ulonglong taking an explicit byte count: the value is
// masked to 8*nbytes bits, its bytes are reversed by shifting byte by
// byte, and main() checks the value assertions from the typed-variant
// section (including the double-reverse identity and the symmetric
// patterns). main is added for run mode; the C test is -fsyntax-only.
fn mask_bytes(v: c_ulonglong, nbytes: i32) -> c_ulonglong {
    var m: c_ulonglong = 0;
    if (nbytes == 8) { return v; }
    var i: i32 = 0;
    while (i < nbytes * 8) {
        m = (m << 1) | 1;
        i += 1;
    }
    return v & m;
}

fn memrev(v: c_ulonglong, nbytes: i32) -> c_ulonglong {
    var x: c_ulonglong = mask_bytes(v, nbytes);
    var r: c_ulonglong = 0;
    var i: i32 = 0;
    while (i < nbytes) {
        var byte: c_ulonglong = (x >> (i * 8)) & 255;
        r = (r << 8) | byte;
        i += 1;
    }
    return r;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var all: c_ulonglong = 18446744073709551615;
    if (memrev(171, 1) != 171) { bad += 1; }
    if (memrev(4660, 2) != 13330) { bad += 1; }
    if (memrev(305419896, 4) != 2018915346) { bad += 1; }
    if (memrev(1311768467463790320, 8) != 17356517385562371090) { bad += 1; }
    if (memrev(0, 2) != 0) { bad += 1; }
    if (memrev(0, 4) != 0) { bad += 1; }
    if (memrev(0, 8) != 0) { bad += 1; }
    if (memrev(65535, 2) != 65535) { bad += 1; }
    if (memrev(4294967295, 4) != 4294967295) { bad += 1; }
    if (memrev(all, 8) != all) { bad += 1; }
    if (memrev(memrev(4660, 2), 2) != 4660) { bad += 1; }
    if (memrev(memrev(305419896, 4), 4) != 305419896) { bad += 1; }
    if (memrev(memrev(1311768467463790320, 8), 8) != 1311768467463790320) { bad += 1; }
    if (memrev(57005, 2) != 44510) { bad += 1; }
    if (memrev(3735928559, 4) != 4022250974) { bad += 1; }
    if (memrev(72623859790382856, 8) != 578437695752307201) { bad += 1; }
    if (memrev(43947, 2) != 43947) { bad += 1; }
    if (memrev(2882391467, 4) != 2882391467) { bad += 1; }
    if (memrev(72623859773407745, 8) != 72623859773407745) { bad += 1; }
    return bad;
}
