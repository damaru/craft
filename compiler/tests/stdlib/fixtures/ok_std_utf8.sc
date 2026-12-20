// Runtime coverage for std/utf8: validation, decode/encode, errors, and
// maximal-subpart replacement in chars().
use u = include(std/utf8.sc);
use io = cinclude("stdio.h");
fn errcode(e: u.Utf8Err) -> i32 { return e.kind as i32; }
fn main() -> i32 {
    const ascii: str = "abc";
    const ub2: [4]u8 = [0x68, 0xC3, 0xA9, 0x6C];
    const ub4: [5]u8 = [0x41, 0xF0, 0x9F, 0x98, 0x80];
    const s2: str = str.from_bytes(ub2[..]);
    const s4: str = str.from_bytes(ub4[..]);
    unsafe {
        io.printf("valid=%d %d %d %d\n", u.is_valid(ascii) as i32, u.is_valid(s2) as i32, u.is_valid(s4) as i32, u.is_valid("") as i32);
        io.printf("count=%zu %zu %zu %zu\n", u.char_count(ascii), u.char_count(s2), u.char_count(s4), u.char_count(""));
        io.printf("len_utf8=%zu %zu %zu %zu\n", u.len_utf8('a'), u.len_utf8('\u{E9}'), u.len_utf8('\u{4E00}'), u.len_utf8('\u{1F600}'));
        const ea: ([4]u8, usize) = u.encode('A');
        const ee: ([4]u8, usize) = u.encode('\u{E9}');
        const e4: ([4]u8, usize) = u.encode('\u{1F600}');
        io.printf("enc=%zu:%u%u %zu:%u%u %zu:%u%u%u%u\n", ea.1, ea.0[0] as c_uint, ea.0[1] as c_uint, ee.1, ee.0[0] as c_uint, ee.0[1] as c_uint, e4.1, e4.0[0] as c_uint, e4.0[1] as c_uint, e4.0[2] as c_uint, e4.0[3] as c_uint);
        var buf: [8]u8;
        const n1: usize = u.encode_into('\u{E9}', ^buf[..]);
        io.printf("into=%zu %u %u\n", n1, buf[0] as c_uint, buf[1] as c_uint);
        io.printf("bound=%d %d %d\n", u.is_char_boundary(s2, 2) as i32, u.is_char_boundary(s2, 1) as i32, u.is_char_boundary(ascii, 5) as i32);
        match u.decode(s2) { Ok(pair) => { io.printf("dec=%x %zu\n", pair.0 as u32, pair.1); } Err(_) => { return 1; } }
        match u.decode("") { Ok(_) => { return 2; } Err(e) => { io.printf("decempty=%d %d\n", errcode(e), e.at as i32); } }
        var it = u.chars(s4);
        var cs: u32 = 0; var cnt: usize = 0;
        while true { match it.next() { Some(c) => { cs = cs + (c as u32); cnt = cnt + 1; } None => { break; } } }
        io.printf("iter=%zu sum=%x rest=%zu\n", cnt, cs, it.as_str().len);
        const bad1: [3]u8 = [0xE2, 0x82, 0x41];
        const bad2: [2]u8 = [0xE2, 0x82];
        const bad3: [2]u8 = [0x80, 0x80];
        const bad4: [4]u8 = [0xF0, 0x90, 0x80, 0x41];
        const bs1: str = str.from_bytes(bad1[..]);
        const bs2: str = str.from_bytes(bad2[..]);
        const bs3: str = str.from_bytes(bad3[..]);
        const bs4: str = str.from_bytes(bad4[..]);
        io.printf("badcount=%zu %zu %zu %zu\n", u.char_count(bs1), u.char_count(bs2), u.char_count(bs3), u.char_count(bs4));
        var bi = u.chars(bs1);
        match bi.next() { Some(c) => { io.printf("max1=%x\n", c as u32); } None => { return 3; } }
        match bi.next() { Some(c) => { io.printf("max2=%x\n", c as u32); } None => { return 4; } }
        io.printf("maxrest=%zu\n", bi.as_str().len);
    }
    const ov: [2]u8 = [0xC0, 0xAF];
    const sur: [3]u8 = [0xED, 0xA0, 0x80];
    const oor: [4]u8 = [0xF4, 0x90, 0x80, 0x80];
    const tr: [2]u8 = [0xC3, 0x28];
    const inv: [2]u8 = [0x41, 0x80];
    const oks: [4]u8 = [0xF0, 0x9F, 0x98, 0x80];
    match u.validate(ov[..]) { Ok(_) => { return 10; } Err(e) => { unsafe { io.printf("ov=%d %zu\n", errcode(e), e.at); } } }
    match u.validate(sur[..]) { Ok(_) => { return 11; } Err(e) => { unsafe { io.printf("sur=%d %zu\n", errcode(e), e.at); } } }
    match u.validate(oor[..]) { Ok(_) => { return 12; } Err(e) => { unsafe { io.printf("oor=%d %zu\n", errcode(e), e.at); } } }
    match u.validate(tr[..]) { Ok(_) => { return 13; } Err(e) => { unsafe { io.printf("tr=%d %zu\n", errcode(e), e.at); } } }
    match u.validate(inv[..]) { Ok(_) => { return 14; } Err(e) => { unsafe { io.printf("inv=%d %zu\n", errcode(e), e.at); } } }
    match u.validate(oks[..]) { Ok(s) => { unsafe { io.printf("ok=%zu\n", s.len); } } Err(_) => { return 15; } }
    return 0;
}
