use hash = include(std/hash.sc);

fn main() -> i32 {
    // FNV-1a 64-bit conformance vectors (spec/lib/hash.md).
    var empty: [1]u8;
    var a1: [1]u8; a1[0] = 97;
    var foobar: [6]u8; foobar[0]=102; foobar[1]=111; foobar[2]=111; foobar[3]=98; foobar[4]=97; foobar[5]=114;
    if hash.fnv1a64(empty[0..0]) != 0xcbf29ce484222325 { return 1; }
    if hash.fnv1a64(a1[0..1]) != 0xaf63dc4c8601ec8c { return 2; }
    if hash.fnv1a64(foobar[0..6]) != 0x85944171f73967e8 { return 3; }

    // Fnv1a64 hasher streaming, snapshot, and keyed ignores key.
    var f1 = hash.Fnv1a64.new();
    var f2 = hash.Fnv1a64.keyed(9, 10);
    var abc: [3]u8; abc[0]=97; abc[1]=98; abc[2]=99;
    f1.write(abc[0..3]);
    f2.write(abc[0..3]);
    if f1.finish() != f2.finish() { return 4; }
    if f1.finish() != hash.fnv1a64(abc[0..3]) { return 5; }
    // finish does not modify the state: write more after finish.
    f1.write(a1[0..1]);
    if f1.finish() == hash.fnv1a64(abc[0..3]) { return 6; }

    // SipHash-2-4 conformance vectors with key bytes 00..0f.
    var key: [16]u8;
    var i: usize = 0;
    while i < 16 { key[i] = i as u8; i = i + 1; }
    var h24a = hash.SipHash24.from_key(key);
    if h24a.finish() != 0x726fdb47dd0e0e31 { return 7; }
    var h24b = hash.SipHash24.from_key(key);
    var z1: [1]u8; z1[0] = 0;
    h24b.write(z1[0..1]);
    if h24b.finish() != 0x74f839c593dc67fd { return 8; }
    // Chunking independence: writing abc in two chunks equals one write.
    var h24c = hash.SipHash24.keyed(1, 2);
    var h24d = hash.SipHash24.keyed(1, 2);
    h24c.write(abc[0..3]);
    h24d.write(abc[0..1]);
    h24d.write(abc[1..3]);
    if h24c.finish() != h24d.finish() { return 9; }
    // One-shot equals streaming.
    if hash.siphash24(1, 2, abc[0..3]) != h24c.finish() { return 10; }

    // SipHash-1-3 determinism and key sensitivity.
    var h13a = hash.SipHash13.from_key(key);
    var h13b = hash.SipHash13.from_key(key);
    h13a.write(abc[0..3]);
    h13b.write(abc[0..3]);
    if h13a.finish() != h13b.finish() { return 11; }
    var h13c = hash.SipHash13.keyed(3, 4);
    var h13d = hash.SipHash13.keyed(3, 5);
    h13c.write(abc[0..3]);
    h13d.write(abc[0..3]);
    if h13c.finish() == h13d.finish() { return 12; }
    if hash.siphash13(3, 4, abc[0..3]) != h13c.finish() { return 13; }
    // SipHash-1-3 reference vectors (same key 00..0f): empty and key (1,2) "abc".
    var h13e = hash.SipHash13.from_key(key);
    if h13e.finish() != 0xabac0158050fc4dc { return 27; }
    if hash.siphash13(1, 2, abc[0..3]) != 0x27dfc47cf121981a { return 28; }

    // SHA-256 conformance: empty and "abc".
    const d0 = hash.sha256(empty[0..0]);
    const exp0: [32]u8 = [
        0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14,
        0x9a, 0xfb, 0xf4, 0xc8, 0x99, 0x6f, 0xb9, 0x24,
        0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b, 0x93, 0x4c,
        0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55,
    ];
    var di: usize = 0;
    while di < 32 {
        if d0[di] != exp0[di] { return 14; }
        di = di + 1;
    }
    const dabc = hash.sha256(abc[0..3]);
    const expabc: [32]u8 = [
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea,
        0x41, 0x41, 0x40, 0xde, 0x5d, 0xae, 0x22, 0x23,
        0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c,
        0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad,
    ];
    di = 0;
    while di < 32 {
        if dabc[di] != expabc[di] { return 15; }
        di = di + 1;
    }
    // Sha256.update chunking independence.
    var s1 = hash.Sha256.new();
    var s2 = hash.Sha256.new();
    s1.update(abc[0..3]);
    s2.update(abc[0..1]);
    s2.update(abc[1..3]);
    const ds1 = s1.finish();
    const ds2 = s2.finish();
    i = 0;
    while i < 32 { if ds1[i] != ds2[i] { return 16; } i = i + 1; }
    // finish does not modify state, and reset restores the empty state.
    const ds1b = s1.finish();
    i = 0;
    while i < 32 { if ds1b[i] != ds1[i] { return 17; } i = i + 1; }
    s1.reset();
    const dr = s1.finish();
    i = 0;
    while i < 32 { if dr[i] != d0[i] { return 18; } i = i + 1; }

    // Constant-time comparison: equal, unequal, different lengths.
    var x: [4]u8 = [1, 2, 3, 4];
    var y: [4]u8 = [1, 2, 3, 4];
    var z: [4]u8 = [1, 2, 3, 5];
    if !hash.ct_eq(x[0..4], y[0..4]) { return 19; }
    if hash.ct_eq(x[0..4], z[0..4]) { return 20; }
    if hash.ct_eq(x[0..4], x[0..3]) { return 21; }
    if !hash.ct_eq(x[0..0], x[0..0]) { return 22; }

    // mix64 fixed point and combine order sensitivity; hash_bytes = mix64(fnv1a64).
    if hash.mix64(0) != 0 { return 23; }
    const hb = hash.hash_bytes(abc[0..3]);
    if hb != hash.mix64(hash.fnv1a64(abc[0..3])) { return 24; }
    const hs = hash.hash_str("abc");
    if hs != hb { return 25; }
    if hash.combine(hash.combine(0, 1), 2) == hash.combine(hash.combine(0, 2), 1) { return 26; }

    return 0;
}
