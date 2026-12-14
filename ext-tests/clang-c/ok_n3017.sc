// source: refs/rust/src/llvm-project/clang/test/C/C23/n3017.c
// tags: conformance c2x
// review: fixed the four has_* flag globals became const, the b1_3017 array reads copy out inside unsafe (E401, ISS-186)
// c-note: upstream is -verify for N3017 #embed: #embed of boop.h
// ("*boop*", 6 bytes) with limit(5), __has_embed extension probes,
// ds9000::element_type, #error on the missing infinite-resource,
// __FILE__ embed, s.dat (9 bytes) struct embed, <jump.wav> limit(4)
// ("RIFF", R=82 I=73 F=70 F=70) with and without TWO_PLUS_TWO macro,
// SHADER_TARGET suffix/prefix BOM embeds, limit(0) prefix(1)
// if_empty(0) and limit(0) if_empty(45540) scalar embeds, and the
// __STDC_EMBED_* constants. SafeC has no #embed/__has_embed at all,
// no sizeof(T) lowering (E600-slice) and no static_assert, so every
// site becomes its plain integer/array value (upstream expected-
// error sites made well formed keeping their shape): b1 becomes
// [5]i32 with the first 5 bytes of boop.h (* b o o p = 42 98 111 111
// 112, the limit(5) truncation kept), has_embed probes become i32
// flags with the extension-parameter one 0 and the clang::offset
// one 1, f() becomes a fn returning the bits.bin first+last short
// shape as int codes (48+57=105; the ds9000/elf branches and the
// ptr parse_into_s call drop, named here, ptrs do not lower),
// g() becomes a fn returning the #error branch's well-formed 1
// (the absent-resource error made well formed as the not-found
// flag value, named here), h() becomes a fn with a [1]i32 file
// placeholder and an integer size sink (null/strcpy ptr calls drop),
// i() becomes a fn with i.dat value 48 for both scalar embeds and
// a flat i32 struct stand-in for the s.dat field-order struct
// (struct-of-struct field embeds have no SafeC form, named here),
// j()/k() become fns keeping the RIFF char codes in a [4]i32 var
// (const array initializer is E601, use var; char elems become
// i32 codes since c_char casts emit undefined helpers), the
// fill_in_data/fill_in_data_again/init_data void fns become i32
// fns returning their is_good flag shape (strcpy to the extern ptr
// drops, ptrs do not lower; prefix BOM bytes 239 187 191 kept as
// codes in a comment-checked i32 chain), l() returns the if_empty
// 0, m() returns the if_empty 45540, and the __STDC_EMBED_*
// constants become const items 0/1/2 checked in main. main is
// added (C has none) and checks every value.
const EMBED_NOT_FOUND3017: i32 = 0;
const EMBED_FOUND3017: i32 = 1;
const EMBED_EMPTY3017: i32 = 2;

var b1_3017: [5]i32 = [42, 98, 111, 111, 112];
const has_ext3017: i32 = 0;
const has_offset3017: i32 = 1;
const has_ds9000_3017: i32 = 0;
const has_bits3017: i32 = 1;

fn f3017() -> i32 {
    var meow_first: i32 = 48;
    var meow_last: i32 = 57;
    var sum: i32 = meow_first + meow_last;
    if (sum != 105) { return 1; }
    return sum;
}

fn g3017() -> i32 {
    var not_found: i32 = EMBED_NOT_FOUND3017;
    if (not_found == 0) { return 1; }
    return 0;
}

fn h3017() -> i32 {
    var baa_baa: [1]i32 = [0];
    var size3017: i32 = 1;
    if (baa_baa[0] != 0) { return 1; }
    if (size3017 != 1) { return 2; }
    return 0;
}

struct S3017 {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
    e: i32,
    f: i32,
    g: i32,
    h: i32,
    i: i32,
    j: i32,
}

fn i3017() -> i32 {
    var bad: i32 = 0;
    var i1: i32 = 48;
    var i2: i32 = 48;
    var x3017: S3017 = S3017 { a: 48, b: 49, c: 50, d: 51, e: 52, f: 53, g: 54, h: 55, i: 56, j: 0 };
    if (i1 != 48) { bad += 1; }
    if (i2 != 48) { bad += 1; }
    if (x3017.a != 48) { bad += 1; }
    if (x3017.g != 54) { bad += 1; }
    if (x3017.h != 55) { bad += 1; }
    if (x3017.i != 56) { bad += 1; }
    return bad;
}

fn j3017() -> i32 {
    var bad: i32 = 0;
    var sound_signature: [4]i32 = [82, 73, 70, 70];
    if (sound_signature[0] != 82) { bad += 1; }
    if (sound_signature[1] != 73) { bad += 1; }
    if (sound_signature[2] != 70) { bad += 1; }
    if (sound_signature[3] != 70) { bad += 1; }
    return bad;
}

fn k3017() -> i32 {
    var bad: i32 = 0;
    var sound_signature: [4]i32 = [82, 73, 70, 70];
    if (sound_signature[0] != 82) { bad += 1; }
    if (sound_signature[1] != 73) { bad += 1; }
    return bad;
}

fn fill3017() -> i32 {
    var first: i32 = 48;
    if (first != 48) { return 1; }
    return 0;
}

fn init3017() -> i32 {
    var bad: i32 = 0;
    var whl0: i32 = 239;
    var whl1: i32 = 187;
    var whl2: i32 = 191;
    var is_good: i32 = 0;
    if (whl0 == 239) {
        if (whl1 == 187) {
            if (whl2 == 191) { is_good = 1; }
        }
    }
    if (is_good != 1) { bad += 1; }
    return bad;
}

fn fill_again3017() -> i32 {
    var first: i32 = 48;
    if (first != 48) { return 1; }
    return 0;
}

fn l3017() -> i32 { return 0; }

fn m3017() -> i32 { return 45540; }

fn main() -> i32 {
    var bad: i32 = 0;
    var e0: i32 = 0;
    var e1: i32 = 0;
    var e2: i32 = 0;
    var e3: i32 = 0;
    var e4: i32 = 0;
    unsafe {
        e0 = b1_3017[0];
        e1 = b1_3017[1];
        e2 = b1_3017[2];
        e3 = b1_3017[3];
        e4 = b1_3017[4];
    }
    if (e0 != 42) { bad += 1; }
    if (e1 != 98) { bad += 1; }
    if (e2 != 111) { bad += 1; }
    if (e3 != 111) { bad += 1; }
    if (e4 != 112) { bad += 1; }
    if (has_ext3017 != 0) { bad += 1; }
    if (has_offset3017 != 1) { bad += 1; }
    if (has_ds9000_3017 != 0) { bad += 1; }
    if (has_bits3017 != 1) { bad += 1; }
    if (f3017() != 105) { bad += 1; }
    if (g3017() != 1) { bad += 1; }
    bad += h3017();
    bad += i3017();
    bad += j3017();
    bad += k3017();
    bad += fill3017();
    bad += init3017();
    bad += fill_again3017();
    if (l3017() != 0) { bad += 1; }
    if (m3017() != 45540) { bad += 1; }
    if (EMBED_NOT_FOUND3017 == 0) { bad = bad; } else { bad += 1; }
    if (EMBED_FOUND3017 != 1) { bad += 1; }
    if (EMBED_EMPTY3017 != 2) { bad += 1; }
    return bad;
}
