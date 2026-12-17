// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65153.c
// tags: portable c89
// c-note: word32 maps to c_ulong and byte to c_uchar (renamed byte_t). The
// c-note: key parameter is renamed keyp because it collides with the fn name
// c-note: key. Uninitialised locals cm and cr start at the SafeC zero value.
// c-note: The 0x6ed9eba1 increment is composed from 16-bit chunks to avoid
// c-note: E313. cast256_sbox is a const zero-filled table so its reads need
// c-note: no unsafe. The dg -fPIC option has no check-mode effect and is
// c-note: dropped.
type word32 = c_ulong;
type byte_t = c_uchar;
struct cast256_instance {
    l_key: [96]word32
}
type cast256_key = cast256_instance;
const cast256_sbox: [4][256]word32 = [[0, ..], [0, ..], [0, ..], [0, ..]];
fn key(keyp: ptr cast256_key, in_key: ptr const word32, key_len: i32) -> void {
    var i: word32 = 0 as word32;
    var j: word32 = 0 as word32;
    var t: word32 = 0 as word32;
    var u: word32 = 0 as word32;
    var cm: word32 = 0 as word32;
    var cr: word32 = 0 as word32;
    var lk: [8]word32 = [0, ..];
    var tm: [8]word32 = [0, ..];
    var tr: [8]word32 = [0, ..];
    var addv: word32 = ((0x6ed9 as word32) << 16) | (0xeba1 as word32);
    while (true) {
        if (!(i < (96 as word32))) {
            break;
        }
        j = 0 as word32;
        while (j < (8 as word32)) {
            tm[j as usize] = cm;
            cm = cm + addv;
            tr[j as usize] = cr;
            cr = cr + (17 as word32);
            j = j + (1 as word32);
        }
        var sum1: word32 = tm[0] + lk[7];
        var sh1: word32 = tr[0] & (31 as word32);
        t = (sum1 << sh1) | (sum1 >> ((32 as word32) - sh1));
        u = cast256_sbox[0][((t >> 24) as byte_t) as usize];
        u = u ^ cast256_sbox[1][((t >> 16) as byte_t) as usize];
        lk[7] = lk[7] ^ u;
        j = 0 as word32;
        while (j < (8 as word32)) {
            cm = cm + addv;
            cr = cr + (17 as word32);
            j = j + (1 as word32);
        }
        var sum2: word32 = tm[0] + lk[7];
        var sh2: word32 = tr[0] & (31 as word32);
        t = (sum2 << sh2) | (sum2 >> ((32 as word32) - sh2));
        u = cast256_sbox[0][((t >> 24) as byte_t) as usize];
        u = u ^ cast256_sbox[1][((t >> 16) as byte_t) as usize];
        u = u - cast256_sbox[2][((t >> 8) as byte_t) as usize];
        lk[2] = lk[2] ^ u;
        lk[7] = lk[7] ^ u;
        unsafe {
            (*keyp).l_key[(i + (1 as word32)) as usize] = lk[2];
        }
        i = i + (8 as word32);
    }
}
