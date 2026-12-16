// q: Q93
// p14: percent-encoding sets, decode (escapes and plus_as_space), error
// indices and the no-partial-output rule (spec/lib/encoding.md §Percent).
use enc = include(std/encoding.sc);

fn streq(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a[i] != b[i] { return false; }
        i = i + 1;
    }
    return true;
}

fn is_oos(e: enc.EncodingErr) -> bool {
    return match e { enc.EncodingErr.OutOfSpace => { true } _ => { false } };
}

fn escape_at(e: enc.EncodingErr, want: usize) -> bool {
    return match e {
        enc.EncodingErr.InvalidEscape(i) => { i == want }
        _ => { false }
    };
}

fn pct_is(src: []u8, expect: str, set: enc.PercentSet, dst: ^[]u8) -> bool {
    match enc.percent_encode(src, dst, set) {
        Ok(n) => { return streq(str.from_bytes(dst[0..n]), expect); }
        Err(e) => { return false; }
    }
}

fn dec_is(text: str, expect: str, plus: bool, dst: ^[]u8) -> bool {
    match enc.percent_decode(text, dst, plus) {
        Ok(n) => { return streq(str.from_bytes(dst[0..n]), expect); }
        Err(e) => { return false; }
    }
}


fn bad_escape(text: str, want: usize) -> bool {
    var tmp: [8]u8 = [0,0,0,0,0,0,0,0];
    match enc.percent_decode(text, ^tmp[..], false) {
        Ok(n) => { return false; }
        Err(e) => { return escape_at(e, want); }
    }
}

fn main() -> i32 {
    var buf: [32]u8 = [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0];
    var unres: [8]u8 = [65, 122, 57, 45, 46, 95, 126, 33]; // Az9-._~!
    if !pct_is(unres[..], "Az9-._~%21", enc.PercentSet.Unreserved, ^buf[..]) { return 1; }
    var path: [8]u8 = [97, 32, 98, 38, 99, 47, 58, 64]; // a b&c/:@
    if !pct_is(path[..], "a%20b&c/:@", enc.PercentSet.Path, ^buf[..]) { return 2; }
    var query: [9]u8 = [97, 63, 98, 61, 99, 38, 100, 47, 63]; // a?b=c&d/?
    if !pct_is(query[..], "a?b=c&d/?", enc.PercentSet.Query, ^buf[..]) { return 3; }
    var form: [5]u8 = [97, 32, 42, 126, 33]; // a *~!
    if !pct_is(form[..], "a+*%7E%21", enc.PercentSet.Form, ^buf[..]) { return 4; }
    var hi: [1]u8 = [128];
    if !pct_is(hi[..], "%80", enc.PercentSet.Unreserved, ^buf[..]) { return 5; }
    var zero: [1]u8 = [0];
    if !pct_is(zero[0..0], "", enc.PercentSet.Form, ^buf[..]) { return 6; }

    // Lengths.
    match enc.percent_encoded_len(unres[..], enc.PercentSet.Unreserved) {
        Some(n) => { if n != 10 { return 7; } }
        None => { return 7; }
    }
    match enc.percent_encoded_len(form[..], enc.PercentSet.Form) {
        Some(n) => { if n != 9 { return 8; } }
        None => { return 8; }
    }

    // Decode: escapes of either case, literals, plus as space when asked.
    if !dec_is("%41%62%43", "AbC", false, ^buf[..]) { return 9; }
    if !dec_is("%2f%2F", "//", false, ^buf[..]) { return 10; }
    if !dec_is("a+b", "a b", true, ^buf[..]) { return 11; }
    if !dec_is("a+b", "a+b", false, ^buf[..]) { return 12; }
    if !dec_is("a%20b", "a b", false, ^buf[..]) { return 13; }
    if !dec_is("x~!*", "x~!*", false, ^buf[..]) { return 14; }
    if !dec_is("", "", false, ^buf[..]) { return 15; }
    var rawbuf: [4]u8 = [0, 0, 0, 0];
    match enc.percent_decode("%80%ff", ^rawbuf[..], false) {
        Ok(n) => {
            if n != 2 { return 16; }
            if rawbuf[0] != 128 || rawbuf[1] != 255 { return 17; }
        }
        Err(e) => { return 18; }
    }

    // Invalid escapes name the index of the %.
    if !bad_escape("ab%2", 2) { return 19; }
    if !bad_escape("%4", 0) { return 20; }
    if !bad_escape("a%zz", 1) { return 21; }
    if !bad_escape("abc%", 3) { return 22; }
    // Out of space leaves dst untouched.
    var small: [1]u8 = [230];
    match enc.percent_encode(unres[..], ^small[..], enc.PercentSet.Unreserved) {
        Ok(n) => { return 23; }
        Err(e) => {
            if !is_oos(e) { return 24; }
            if small[0] != 230 { return 25; }
        }
    }
    match enc.percent_decode("%41%42", ^small[..], false) {
        Ok(n) => { return 26; }
        Err(e) => {
            if !is_oos(e) { return 27; }
            if small[0] != 230 { return 28; }
        }
    }
    // _str form.
    var sbuf: [16]u8 = [0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0];
    match enc.percent_encode_str(form[..], ^sbuf[..], enc.PercentSet.Form) {
        Ok(s) => { if !streq(s, "a+*%7E%21") { return 29; } }
        Err(e) => { return 30; }
    }
    return 0;
}
