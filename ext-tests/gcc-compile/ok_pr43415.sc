// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43415.c
// tags: portable c89
// c-note: the five identical inner loops get distinct counters j1..j5
// c-note: and the second outer loop uses i2, because SafeC rejects a
// c-note: second for(var ...) with the same name in one block (E201).
fn main() -> i32 {
    var table: [256]c_ulonglong = [0, ..];
    for (var i: c_uint = 0; i < 256; i += 1) {
        var x: c_uchar = i as c_uchar;
        for (var j1: c_ulonglong = 0; j1 < 5; j1 += 1) {
            x += x << 1;
            x ^= x >> 1;
        }
        for (var j2: c_ulonglong = 0; j2 < 5; j2 += 1) {
            x += x << 1;
            x ^= x >> 1;
        }
        for (var j3: c_ulonglong = 0; j3 < 5; j3 += 1) {
            x += x << 1;
            x ^= x >> 1;
        }
        for (var j4: c_ulonglong = 0; j4 < 5; j4 += 1) {
            x += x << 1;
            x ^= x >> 1;
        }
        for (var j5: c_ulonglong = 0; j5 < 5; j5 += 1) {
            x += x << 1;
            x ^= x >> 1;
        }
        table[i as usize] = table[i as usize] ^ ((x as c_ulonglong) << 16);
    }
    for (var i2: c_uint = 0; i2 < 256; i2 += 1) {
        if ((table[i2 as usize] & 255) == (i2 as c_ulonglong)) {
            return 1;
        }
    }
    return 0;
}
