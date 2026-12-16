// q: Q93
// p14: RFC 4648 Base64 vectors (standard and URL-safe alphabets, padded and
// unpadded), the strict decoder's error order and the no-partial-output rule.
use enc = include(std/encoding.sc);
use c = cinclude("string.h");

// Byte-wise: a prefix view built by str.from_bytes is not NUL-terminated.
fn streq(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a[i] != b[i] { return false; }
        i = i + 1;
    }
    return true;
}

fn is_length(e: enc.EncodingErr) -> bool {
    return match e { enc.EncodingErr.InvalidLength => { true } _ => { false } };
}

fn is_oos(e: enc.EncodingErr) -> bool {
    return match e { enc.EncodingErr.OutOfSpace => { true } _ => { false } };
}

fn is_pad(e: enc.EncodingErr) -> bool {
    return match e { enc.EncodingErr.InvalidPadding => { true } _ => { false } };
}

fn is_noncanon(e: enc.EncodingErr) -> bool {
    return match e { enc.EncodingErr.NonCanonical => { true } _ => { false } };
}

fn invalid_at(e: enc.EncodingErr, want: usize) -> bool {
    return match e {
        enc.EncodingErr.InvalidChar(i) => { i == want }
        _ => { false }
    };
}

fn enc_is(src: []u8, expect: str, cfg: enc.Base64Cfg, dst: ^[]u8) -> bool {
    match enc.base64_encode(src, dst, cfg) {
        Ok(n) => { return streq(str.from_bytes(dst[0..n]), expect); }
        Err(e) => { return false; }
    }
}

fn dec_is(text: str, expect: str, cfg: enc.Base64Cfg, dst: ^[]u8) -> bool {
    match enc.base64_decode(text, dst, cfg) {
        Ok(n) => { return streq(str.from_bytes(dst[0..n]), expect); }
        Err(e) => { return false; }
    }
}

fn main() -> i32 {
    var buf: [32]u8 = [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0];
    var f1: [1]u8 = [102];
    var f2: [2]u8 = [102, 111];
    var f3: [3]u8 = [102, 111, 111];
    var f4: [4]u8 = [102, 111, 111, 98];
    var f5: [5]u8 = [102, 111, 111, 98, 97];
    var f6: [6]u8 = [102, 111, 111, 98, 97, 114];
    var zero: [1]u8 = [0];
    var u1: [1]u8 = [251];
    var u2: [2]u8 = [255, 254];
    var u3: [3]u8 = [251, 255, 191];

    if !enc_is(f1[0..0], "", enc.BASE64_STD, ^buf[..]) { return 1; }
    if !enc_is(f1[..], "Zg==", enc.BASE64_STD, ^buf[..]) { return 2; }
    if !enc_is(f2[..], "Zm8=", enc.BASE64_STD, ^buf[..]) { return 3; }
    if !enc_is(f3[..], "Zm9v", enc.BASE64_STD, ^buf[..]) { return 4; }
    if !enc_is(f4[..], "Zm9vYg==", enc.BASE64_STD, ^buf[..]) { return 5; }
    if !enc_is(f5[..], "Zm9vYmE=", enc.BASE64_STD, ^buf[..]) { return 6; }
    if !enc_is(f6[..], "Zm9vYmFy", enc.BASE64_STD, ^buf[..]) { return 7; }
    if !enc_is(f1[..], "Zg", enc.BASE64_URL_NOPAD, ^buf[..]) { return 8; }
    if !enc_is(f2[..], "Zm8", enc.BASE64_URL_NOPAD, ^buf[..]) { return 9; }
    if !enc_is(f3[..], "Zm9v", enc.BASE64_URL_NOPAD, ^buf[..]) { return 10; }
    // Alphabets: +/ standard, -_ URL-safe.
    if !enc_is(u1[..], "+w==", enc.BASE64_STD, ^buf[..]) { return 11; }
    if !enc_is(u1[..], "-w==", enc.BASE64_URL, ^buf[..]) { return 12; }
    if !enc_is(u2[..], "//4=", enc.BASE64_STD, ^buf[..]) { return 13; }
    if !enc_is(u2[..], "__4=", enc.BASE64_URL, ^buf[..]) { return 14; }
    if !enc_is(u3[..], "+/+/", enc.BASE64_STD, ^buf[..]) { return 15; }
    if !enc_is(u3[..], "-_-_", enc.BASE64_URL, ^buf[..]) { return 16; }
    if !enc_is(zero[..], "AA==", enc.BASE64_STD, ^buf[..]) { return 17; }

    // Decode: the empty text and every vector back (round trip).
    if !dec_is("", "", enc.BASE64_STD, ^buf[..]) { return 18; }
    if !dec_is("Zg==", "f", enc.BASE64_STD, ^buf[..]) { return 19; }
    if !dec_is("Zm8=", "fo", enc.BASE64_STD, ^buf[..]) { return 20; }
    if !dec_is("Zm9v", "foo", enc.BASE64_STD, ^buf[..]) { return 21; }
    if !dec_is("Zm9vYg==", "foob", enc.BASE64_STD, ^buf[..]) { return 22; }
    if !dec_is("Zm9vYmE=", "fooba", enc.BASE64_STD, ^buf[..]) { return 23; }
    if !dec_is("Zm9vYmFy", "foobar", enc.BASE64_STD, ^buf[..]) { return 24; }
    if !dec_is("Zg", "f", enc.BASE64_URL_NOPAD, ^buf[..]) { return 25; }
    if !dec_is("Zm8", "fo", enc.BASE64_URL_NOPAD, ^buf[..]) { return 26; }
    var ubuf: [8]u8 = [0,0,0,0,0,0,0,0];
    match enc.base64_decode("-_-_", ^ubuf[..], enc.BASE64_URL) {
        Ok(n) => {
            if n != 3 { return 27; }
            if ubuf[0] != 251 || ubuf[1] != 255 || ubuf[2] != 191 { return 27; }
        }
        Err(e) => { return 27; }
    }

    // Lengths.
    match enc.base64_encoded_len(3, enc.BASE64_STD) { Some(n) => { if n != 4 { return 28; } } None => { return 28; } }
    match enc.base64_encoded_len(1, enc.BASE64_STD) { Some(n) => { if n != 4 { return 29; } } None => { return 29; } }
    match enc.base64_encoded_len(1, enc.BASE64_URL_NOPAD) { Some(n) => { if n != 2 { return 30; } } None => { return 30; } }
    match enc.base64_encoded_len(2, enc.BASE64_URL_NOPAD) { Some(n) => { if n != 3 { return 31; } } None => { return 31; } }
    match enc.base64_encoded_len(3, enc.BASE64_URL_NOPAD) { Some(n) => { if n != 4 { return 32; } } None => { return 32; } }
    if enc.base64_decoded_max_len(0) != 0 { return 33; }
    if enc.base64_decoded_max_len(4) != 3 { return 34; }
    if enc.base64_decoded_max_len(6) != 4 { return 35; }

    // Length errors.
    var out: [8]u8 = [0,0,0,0,0,0,0,0];
    match enc.base64_decode("Zm9", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 36; }
        Err(e) => { if !is_length(e) { return 37; } }
    }
    match enc.base64_decode("A", ^out[..], enc.BASE64_URL_NOPAD) {
        Ok(n) => { return 38; }
        Err(e) => { if !is_length(e) { return 39; } }
    }
    // Characters: outside the selected alphabet, '=' without padding.
    match enc.base64_decode("Zm9v!AAA", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 40; }
        Err(e) => { if !invalid_at(e, 4) { return 41; } }
    }
    match enc.base64_decode("Zm9v+AAA", ^out[..], enc.BASE64_URL) {
        Ok(n) => { return 42; }
        Err(e) => { if !invalid_at(e, 4) { return 43; } }
    }
    match enc.base64_decode("Zm9v-AAA", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 44; }
        Err(e) => { if !invalid_at(e, 4) { return 45; } }
    }
    match enc.base64_decode("Zg==", ^out[..], enc.BASE64_URL_NOPAD) {
        Ok(n) => { return 46; }
        Err(e) => { if !invalid_at(e, 2) { return 47; } }
    }
    // Padding placement.
    match enc.base64_decode("A===", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 48; }
        Err(e) => { if !is_pad(e) { return 49; } }
    }
    match enc.base64_decode("A=AA", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 50; }
        Err(e) => { if !is_pad(e) { return 51; } }
    }
    match enc.base64_decode("AB=C", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 52; }
        Err(e) => { if !is_pad(e) { return 53; } }
    }
    // Non-canonical trailing bits.
    match enc.base64_decode("AB==", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 54; }
        Err(e) => { if !is_noncanon(e) { return 55; } }
    }
    match enc.base64_decode("AB", ^out[..], enc.BASE64_URL_NOPAD) {
        Ok(n) => { return 56; }
        Err(e) => { if !is_noncanon(e) { return 57; } }
    }
    match enc.base64_decode("AAB=", ^out[..], enc.BASE64_STD) {
        Ok(n) => { return 58; }
        Err(e) => { if !is_noncanon(e) { return 59; } }
    }
    // Out of space leaves dst untouched (encode and decode).
    var small: [2]u8 = [221, 221];
    match enc.base64_decode("Zm9v", ^small[..], enc.BASE64_STD) {
        Ok(n) => { return 60; }
        Err(e) => {
            if !is_oos(e) { return 61; }
            if small[0] != 221 || small[1] != 221 { return 62; }
        }
    }
    var small_enc: [3]u8 = [222, 222, 222];
    match enc.base64_encode(f3[..], ^small_enc[..], enc.BASE64_STD) {
        Ok(n) => { return 63; }
        Err(e) => {
            if !is_oos(e) { return 64; }
            if small_enc[0] != 222 || small_enc[1] != 222 || small_enc[2] != 222 { return 65; }
        }
    }
    // _str form.
    var sbuf: [8]u8 = [0,0,0,0,0,0,0,0];
    match enc.base64_encode_str(f3[..], ^sbuf[..], enc.BASE64_STD) {
        Ok(s) => { if !streq(s, "Zm9v") { return 66; } }
        Err(e) => { return 67; }
    }
    return 0;
}
