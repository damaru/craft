// q: Q93
// p14: hex vectors, lengths, errors and the no-partial-output rule of
// std/encoding (spec/lib/encoding.md §Hex).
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

fn invalid_at(e: enc.EncodingErr, want: usize) -> bool {
    return match e {
        enc.EncodingErr.InvalidChar(i) => { i == want }
        _ => { false }
    };
}

fn main() -> i32 {
    match enc.hex_digit(48) { Some(v) => { if v != 0 { return 1; } } None => { return 1; } }
    match enc.hex_digit(57) { Some(v) => { if v != 9 { return 2; } } None => { return 2; } }
    match enc.hex_digit(97) { Some(v) => { if v != 10 { return 3; } } None => { return 3; } }
    match enc.hex_digit(70) { Some(v) => { if v != 15 { return 4; } } None => { return 4; } }
    match enc.hex_digit(103) { Some(v) => { return 5; } None => { } }

    match enc.hex_encoded_len(3) { Some(n) => { if n != 6 { return 6; } } None => { return 6; } }
    if enc.hex_decoded_len(7) != 3 { return 7; }

    var src: [3]u8 = [97, 98, 99];
    var dst: [8]u8 = [0, 0, 0, 0, 0, 0, 0, 0];
    match enc.hex_encode(src[..], ^dst[..], false) {
        Ok(n) => {
            if n != 6 { return 8; }
            if !streq(str.from_bytes(dst[0..n]), "616263") { return 9; }
        }
        Err(e) => { return 10; }
    }

    var src2: [2]u8 = [171, 15];
    var dst2: [4]u8 = [0, 0, 0, 0];
    match enc.hex_encode(src2[..], ^dst2[..], true) {
        Ok(n) => {
            if n != 4 { return 11; }
            if !streq(str.from_bytes(dst2[0..n]), "AB0F") { return 12; }
        }
        Err(e) => { return 13; }
    }
    var dst3: [4]u8 = [0, 0, 0, 0];
    match enc.hex_encode(src2[..], ^dst3[..], false) {
        Ok(n) => {
            if !streq(str.from_bytes(dst3[0..n]), "ab0f") { return 14; }
        }
        Err(e) => { return 15; }
    }

    var empty: [1]u8 = [0];
    var edst: [1]u8 = [0];
    match enc.hex_encode(empty[0..0], ^edst[..], false) {
        Ok(n) => { if n != 0 { return 16; } }
        Err(e) => { return 17; }
    }

    // decode, mixed case
    var dec: [4]u8 = [0, 0, 0, 0];
    match enc.hex_decode("616263", ^dec[..]) {
        Ok(n) => {
            if n != 3 { return 18; }
            if dec[0] != 97 || dec[1] != 98 || dec[2] != 99 || dec[3] != 0 { return 19; }
        }
        Err(e) => { return 20; }
    }
    var dec2: [2]u8 = [0, 0];
    match enc.hex_decode("aB0f", ^dec2[..]) {
        Ok(n) => {
            if n != 2 { return 21; }
            if dec2[0] != 171 || dec2[1] != 15 { return 22; }
        }
        Err(e) => { return 23; }
    }
    // odd length checked first
    var dec3: [4]u8 = [0, 0, 0, 0];
    match enc.hex_decode("abc", ^dec3[..]) {
        Ok(n) => { return 24; }
        Err(e) => { if !is_length(e) { return 25; } }
    }
    // first invalid character index
    var dec4: [4]u8 = [0, 0, 0, 0];
    match enc.hex_decode("61g3", ^dec4[..]) {
        Ok(n) => { return 26; }
        Err(e) => { if !invalid_at(e, 2) { return 27; } }
    }
    // out of space leaves dst untouched
    var small: [2]u8 = [170, 170];
    match enc.hex_decode("616263", ^small[..]) {
        Ok(n) => { return 28; }
        Err(e) => {
            if !is_oos(e) { return 29; }
            if small[0] != 170 || small[1] != 170 { return 30; }
        }
    }
    var small_enc: [3]u8 = [187, 187, 187];
    match enc.hex_encode(src[..], ^small_enc[..], false) {
        Ok(n) => { return 31; }
        Err(e) => {
            if !is_oos(e) { return 32; }
            if small_enc[0] != 187 || small_enc[1] != 187 || small_enc[2] != 187 { return 33; }
        }
    }
    // encode_str writes into dst and returns a view of the prefix
    var sdest: [8]u8 = [0, 0, 0, 0, 0, 0, 0, 0];
    match enc.hex_encode_str(src[..], ^sdest[..], true) {
        Ok(s) => { if !streq(s, "616263") { return 34; } }
        Err(e) => { return 35; }
    }
    var ssmall: [2]u8 = [204, 204];
    match enc.hex_encode_str(src[..], ^ssmall[..], false) {
        Ok(s) => { return 36; }
        Err(e) => {
            if !is_oos(e) { return 37; }
            if ssmall[0] != 204 || ssmall[1] != 204 { return 38; }
        }
    }
    return 0;
}
