// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920611-2.c
// tags: portable c89
// c-note: K&R definition normalised; the typedefs ulong/uint/uchar/
// c-note: ushort are folded to the c_* types. register is dropped.
// c-note: 0x00820200 is spelled 2162688. The ks pointer is cast to
// c_ulong* inside unsafe; all S-table and s[] accesses are inside
// c-note: unsafe (S is a var global). S is widened from [1][1] to
// c-note: [8][64] to cover the constant indices the body uses (the
// c-note: checker rejects constant out-of-range indices, E300).
var S: [8][64]c_ulong = [[2162688, ..], ..];
fn body(out0: ptr c_ulong, out1: ptr c_ulong, ks: ptr i32, Eswap0: c_ulong, Eswap1: c_ulong) -> i32 {
    var l: c_ulong = 0;
    var r: c_ulong = 0;
    var t: c_ulong = 0;
    var u: c_ulong = 0;
    var v: c_ulong = 0;
    var s: ptr c_ulong = null;
    var E0: c_ulong = 0;
    var E1: c_ulong = 0;
    unsafe {
        s = ks as ptr c_ulong;
    }
    E0 = Eswap0;
    E1 = Eswap1;
    for (var i: i32 = 0; i < 32; i += 4) {
        unsafe {
            v = r ^ (r >> 16);
            u = v & E0;
            v = v & E1;
            u = (u ^ (u << 16)) ^ r ^ s[i];
            t = (v ^ (v << 16)) ^ r ^ s[i + 1];
            t = (t >> 4) | (t << 28);
            l ^= S[1][t & 63] | S[3][(t >> 8) & 63] | S[5][(t >> 16) & 63] | S[7][(t >> 24) & 63] | S[0][u & 63] | S[2][(u >> 8) & 63] | S[4][(u >> 16) & 63] | S[6][(u >> 24) & 63];
            v = l ^ (l >> 16);
            u = v & E0;
            v = v & E1;
            u = (u ^ (u << 16)) ^ l ^ s[i + 2];
            t = (v ^ (v << 16)) ^ l ^ s[i + 2 + 1];
            t = (t >> 4) | (t << 28);
            r ^= S[1][t & 63];
        }
    }
    t = l;
    l = r;
    r = t;
    t = r;
    r = (l >> 1) | (l << 31);
    l = (t >> 1) | (t << 31);
    unsafe {
        *out0 = l;
        *out1 = r;
    }
    return 0;
}
