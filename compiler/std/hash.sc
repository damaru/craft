// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// vectors (FNV-1a, SipHash-2-4/1-3, SHA-256, ct_eq, reset).
//
// Spec:         spec/lib/hash.md
// Bindings:     none (Tier 1, freestanding)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
//
// REVISIT-M7-RULES:
//   - Hash consistency law is attached below (spec/lib/hash.md §Requirements).
//   - StrKey consistency law:
//     theorem str_key_eq(k: &K) -> eq(ByteLog, log_of(k), log_of(&AsStr.as_str(k)))
//   - Sha256: block loop decreases(rem.len); final padding leaves nbuf == 0.
// ============================================================================

pub struct Fnv1a64 {
    h: u64,
}

pub struct SipHash24 {
    v0: u64,
    v1: u64,
    v2: u64,
    v3: u64,
    tail: u64,
    ntail: usize,
    total: u64,
}

pub struct Sha256 {
    h: [8]u32,
    buf: [64]u8,
    nbuf: usize,
    total: u64,
}

pub struct ByteLog {
    buf: [1024]u8,
    len: usize,
}

pub requirement Hasher(H: type) {
    fn keyed(k0: u64, k1: u64) -> H;
    fn write(self: ^H, data: []u8) -> void;
    fn finish(self: &H) -> u64;
}

// The Hash consistency law (spec/lib/hash.md §Requirements, Q175):
// equal values write equal ByteLogs.
pub requirement Hash(T: type) where Eq(T) {
    fn hash(H: type, self: &T, h: ^H) -> void where Hasher(H);
    law consistent(a: ref(T), b: ref(T), h: holds(equals(a, b))) -> eq(ByteLog, log_of(a), log_of(b));
}

// TODO(M7-RULES): Revisit in M7 to attach StrKey consistency law
pub requirement StrKey(K: type) where AsStr(K), Hash(K) {
}

const MIX_C1: u64 = 0xbf58476d1ce4e5b9;
const MIX_C2: u64 = 0x94d049bb133111eb;
const COMBINE_K: u64 = 0x9e3779b97f4a7c15;
const FNV_OFFSET: u64 = 0xcbf29ce484222325;
const FNV_PRIME: u64 = 0x100000001b3;
const SIP_K0: u64 = 0x736f6d6570736575;
const SIP_K1: u64 = 0x646f72616e646f6d;
const SIP_K2: u64 = 0x6c7967656e657261;
const SIP_K3: u64 = 0x7465646279746573;

pub fn mix64(x_in: u64) -> u64 {
    var z: u64 = x_in;
    z = (z ^ (z >> 30)) * MIX_C1;
    z = (z ^ (z >> 27)) * MIX_C2;
    return z ^ (z >> 31);
}

pub fn combine(seed: u64, h: u64) -> u64 {
    return seed ^ (h + COMBINE_K + (seed << 6) + (seed >> 2));
}

// ---- Fnv1a64 ----

pub fn Fnv1a64.new() -> Fnv1a64 {
    return Fnv1a64 { h: FNV_OFFSET };
}

pub fn Fnv1a64.keyed(k0: u64, k1: u64) -> Fnv1a64 {
    return Fnv1a64.new();
}

pub fn Fnv1a64.write(self: ^Fnv1a64, data: []u8) -> void {
    var i: usize = 0;
    while i < data.len {
        self.h = (self.h ^ (data[i] as u64)) * FNV_PRIME;
        i = i + 1;
    }
}

pub fn Fnv1a64.finish(self: &Fnv1a64) -> u64 {
    return self.h;
}

satisfy Hasher(Fnv1a64) {
    const keyed = Fnv1a64.keyed;
    const write = Fnv1a64.write;
    const finish = Fnv1a64.finish;
}

pub fn fnv1a64(b: []u8) -> u64 {
    var f: Fnv1a64 = Fnv1a64.new();
    f.write(b);
    return f.finish();
}

pub fn hash_bytes(b: []u8) -> u64 {
    return mix64(fnv1a64(b));
}

pub fn hash_str(s: str) -> u64 {
    var f: Fnv1a64 = Fnv1a64.new();
    var i: usize = 0;
    while i < s.len {
        var b: [1]u8;
        b[0] = s[i];
        f.write(b[0..1]);
        i = i + 1;
    }
    return mix64(f.finish());
}

// ---- SipHash-2-4 ----

fn rotl64(x: u64, b: u32) -> u64 {
    return (x << b) | (x >> (64 - b));
}

fn sipround(s: ^SipHash24) -> void {
    s.v0 = s.v0 + s.v1;
    s.v1 = rotl64(s.v1, 13);
    s.v1 = s.v1 ^ s.v0;
    s.v0 = rotl64(s.v0, 32);
    s.v2 = s.v2 + s.v3;
    s.v3 = rotl64(s.v3, 16);
    s.v3 = s.v3 ^ s.v2;
    s.v0 = s.v0 + s.v3;
    s.v3 = rotl64(s.v3, 21);
    s.v3 = s.v3 ^ s.v0;
    s.v2 = s.v2 + s.v1;
    s.v1 = rotl64(s.v1, 17);
    s.v1 = s.v1 ^ s.v2;
    s.v2 = rotl64(s.v2, 32);
}

fn sipround13(s: ^SipHash13) -> void {
    s.v0 = s.v0 + s.v1;
    s.v1 = rotl64(s.v1, 13);
    s.v1 = s.v1 ^ s.v0;
    s.v0 = rotl64(s.v0, 32);
    s.v2 = s.v2 + s.v3;
    s.v3 = rotl64(s.v3, 16);
    s.v3 = s.v3 ^ s.v2;
    s.v0 = s.v0 + s.v3;
    s.v3 = rotl64(s.v3, 21);
    s.v3 = s.v3 ^ s.v0;
    s.v2 = s.v2 + s.v1;
    s.v1 = rotl64(s.v1, 17);
    s.v1 = s.v1 ^ s.v2;
    s.v2 = rotl64(s.v2, 32);
}

pub fn SipHash24.new(k0: u64, k1: u64) -> SipHash24 {
    return SipHash24 {
        v0: SIP_K0 ^ k0,
        v1: SIP_K1 ^ k1,
        v2: SIP_K2 ^ k0,
        v3: SIP_K3 ^ k1,
        tail: 0,
        ntail: 0,
        total: 0,
    };
}

pub fn SipHash24.keyed(k0: u64, k1: u64) -> SipHash24 {
    return SipHash24.new(k0, k1);
}

pub fn SipHash24.from_key(key: [16]u8) -> SipHash24 {
    var k0: u64 = 0;
    var k1: u64 = 0;
    var i: usize = 0;
    while i < 8 {
        k0 = k0 | ((key[i] as u64) << ((i * 8) as u32));
        i = i + 1;
    }
    i = 0;
    while i < 8 {
        k1 = k1 | ((key[i + 8] as u64) << ((i * 8) as u32));
        i = i + 1;
    }
    return SipHash24.new(k0, k1);
}

pub fn SipHash24.write(self: ^SipHash24, data: []u8) -> void {
    var i: usize = 0;
    while i < data.len {
        self.tail = self.tail | ((data[i] as u64) << ((self.ntail * 8) as u32));
        self.ntail = self.ntail + 1;
        self.total = self.total + 1;
        if self.ntail == 8 {
            const m: u64 = self.tail;
            self.v3 = self.v3 ^ m;
            sipround(self);
            sipround(self);
            self.v0 = self.v0 ^ m;
            self.tail = 0;
            self.ntail = 0;
        }
        i = i + 1;
    }
}

pub fn SipHash24.finish(self: &SipHash24) -> u64 {
    var copy_s: SipHash24 = *self;
    const b: u64 = ((copy_s.total & 0xff) << 56) | copy_s.tail;
    copy_s.v3 = copy_s.v3 ^ b;
    sipround(^copy_s);
    sipround(^copy_s);
    copy_s.v0 = copy_s.v0 ^ b;
    copy_s.v2 = copy_s.v2 ^ (0xff as u64);
    sipround(^copy_s);
    sipround(^copy_s);
    sipround(^copy_s);
    sipround(^copy_s);
    return copy_s.v0 ^ copy_s.v1 ^ copy_s.v2 ^ copy_s.v3;
}

satisfy Hasher(SipHash24) {
    const keyed = SipHash24.keyed;
    const write = SipHash24.write;
    const finish = SipHash24.finish;
}


// ---- SipHash-1-3 ----

pub struct SipHash13 {
    v0: u64,
    v1: u64,
    v2: u64,
    v3: u64,
    tail: u64,
    ntail: usize,
    total: u64,
}

pub fn SipHash13.new(k0: u64, k1: u64) -> SipHash13 {
    return SipHash13 {
        v0: SIP_K0 ^ k0,
        v1: SIP_K1 ^ k1,
        v2: SIP_K2 ^ k0,
        v3: SIP_K3 ^ k1,
        tail: 0,
        ntail: 0,
        total: 0,
    };
}

pub fn SipHash13.keyed(k0: u64, k1: u64) -> SipHash13 {
    return SipHash13.new(k0, k1);
}

pub fn SipHash13.from_key(key: [16]u8) -> SipHash13 {
    var k0: u64 = 0;
    var k1: u64 = 0;
    var i: usize = 0;
    while i < 8 {
        k0 = k0 | ((key[i] as u64) << ((i * 8) as u32));
        i = i + 1;
    }
    i = 0;
    while i < 8 {
        k1 = k1 | ((key[i + 8] as u64) << ((i * 8) as u32));
        i = i + 1;
    }
    return SipHash13.new(k0, k1);
}

pub fn SipHash13.write(self: ^SipHash13, data: []u8) -> void {
    var i: usize = 0;
    while i < data.len {
        self.tail = self.tail | ((data[i] as u64) << ((self.ntail * 8) as u32));
        self.ntail = self.ntail + 1;
        self.total = self.total + 1;
        if self.ntail == 8 {
            const m: u64 = self.tail;
            self.v3 = self.v3 ^ m;
            sipround13(self);
            self.v0 = self.v0 ^ m;
            self.tail = 0;
            self.ntail = 0;
        }
        i = i + 1;
    }
}


pub fn SipHash13.finish(self: &SipHash13) -> u64 {
    var copy_s: SipHash13 = *self;
    const b: u64 = ((copy_s.total & 0xff) << 56) | copy_s.tail;
    copy_s.v3 = copy_s.v3 ^ b;
    sipround13(^copy_s);
    copy_s.v0 = copy_s.v0 ^ b;
    copy_s.v2 = copy_s.v2 ^ (0xff as u64);
    sipround13(^copy_s);
    sipround13(^copy_s);
    sipround13(^copy_s);
    return copy_s.v0 ^ copy_s.v1 ^ copy_s.v2 ^ copy_s.v3;
}

satisfy Hasher(SipHash13) {
    const keyed = SipHash13.keyed;
    const write = SipHash13.write;
    const finish = SipHash13.finish;
}

// ---- ByteLog ----

pub fn ByteLog.new() -> ByteLog {
    var buf: [1024]u8;
    return ByteLog { buf: buf, len: 0 };
}

pub fn ByteLog.keyed(k0: u64, k1: u64) -> ByteLog {
    return ByteLog.new();
}

pub fn ByteLog.equals(a: &ByteLog, b: &ByteLog) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a.buf[i] != b.buf[i] { return false; }
        i = i + 1;
    }
    return true;
}

pub fn ByteLog.write(self: ^ByteLog, data: []u8) -> void {
    if data.len > 1024 - self.len {
        trap("ByteLog.write: capacity (1024 bytes) exceeded");
    }
    var i: usize = 0;
    while i < data.len {
        self.buf[self.len] = data[i];
        self.len = self.len + 1;
        i = i + 1;
    }
}

pub fn ByteLog.bytes(a: lifetime, self: ref(a, ByteLog)) -> slice(a, u8) {
    return self.buf[0..self.len];
}

pub fn ByteLog.finish(self: &ByteLog) -> u64 {
    return hash_bytes(self.buf[0..self.len]);
}

satisfy Hasher(ByteLog) {
    const keyed = ByteLog.keyed;
    const write = ByteLog.write;
    const finish = ByteLog.finish;
}

satisfy PartialEq(ByteLog) { const equals = ByteLog.equals; }
satisfy Eq(ByteLog) {
    theorem reflexive by assume("ByteLog equality is reflexive");
    theorem symmetric by assume("ByteLog equality is symmetric");
    theorem transitive by assume("ByteLog equality is transitive");
}

// ---- Sha256 ----

fn rotr32(x: u32, n: u32) -> u32 {
    return (x >> n) | (x << (32 - n));
}

fn sha256_k(i: usize) -> u32 {
    const k: [64]u32 = [
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
    ];
    return k[i];
}

fn sha256_compress(s: ^Sha256, blk: []u8) -> void {
    var w: [64]u32;
    var i: usize = 0;
    while i < 16 {
        const j: usize = i * 4;
        w[i] = ((blk[j] as u32) << 24)
             | ((blk[j + 1] as u32) << 16)
             | ((blk[j + 2] as u32) << 8)
             | (blk[j + 3] as u32);
        i = i + 1;
    }
    while i < 64 {
        const s0: u32 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const s1: u32 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        i = i + 1;
    }
    var a: u32 = s.h[0];
    var b: u32 = s.h[1];
    var c: u32 = s.h[2];
    var d: u32 = s.h[3];
    var e: u32 = s.h[4];
    var f: u32 = s.h[5];
    var g: u32 = s.h[6];
    var hh: u32 = s.h[7];
    i = 0;
    while i < 64 {
        const S1: u32 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        const ch: u32 = (e & f) ^ ((~e) & g);
        const temp1: u32 = hh + S1 + ch + sha256_k(i) + w[i];
        const S0: u32 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        const maj: u32 = (a & b) ^ (a & c) ^ (b & c);
        const temp2: u32 = S0 + maj;
        hh = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
        i = i + 1;
    }
    s.h[0] = s.h[0] + a; s.h[1] = s.h[1] + b; s.h[2] = s.h[2] + c; s.h[3] = s.h[3] + d;
    s.h[4] = s.h[4] + e; s.h[5] = s.h[5] + f; s.h[6] = s.h[6] + g; s.h[7] = s.h[7] + hh;
}

pub fn Sha256.new() -> Sha256 {
    var buf: [64]u8;
    const h: [8]u32 = [
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19,
    ];
    return Sha256 { h: h, buf: buf, nbuf: 0, total: 0 };
}

pub fn Sha256.update(self: ^Sha256, data: []u8) -> void {
    const max_bytes: u64 = 2305843009213693951; // 2^61 - 1
    if (data.len as u64) > max_bytes - self.total {
        trap("Sha256.update: input exceeds 2^61 - 1 bytes");
    }
    var i: usize = 0;
    while i < data.len {
        self.buf[self.nbuf] = data[i];
        self.nbuf = self.nbuf + 1;
        self.total = self.total + 1;
        if self.nbuf == 64 {
            var blk: [64]u8;
            var k: usize = 0;
            while k < 64 { blk[k] = self.buf[k]; k = k + 1; }
            sha256_compress(self, blk[0..64]);
            self.nbuf = 0;
        }
        i = i + 1;
    }
}

pub fn Sha256.finish(self: &Sha256) -> [32]u8 {
    var st: Sha256 = *self;
    const bit_len: u64 = st.total * 8;
    var pad1: [1]u8;
    pad1[0] = 0x80;
    st.update(pad1[0..1]);
    var zero_b: [1]u8;
    zero_b[0] = 0;
    while st.nbuf != 56 {
        st.update(zero_b[0..1]);
    }
    var len_b: [8]u8;
    len_b[0] = ((bit_len >> 56) & 0xff) as u8;
    len_b[1] = ((bit_len >> 48) & 0xff) as u8;
    len_b[2] = ((bit_len >> 40) & 0xff) as u8;
    len_b[3] = ((bit_len >> 32) & 0xff) as u8;
    len_b[4] = ((bit_len >> 24) & 0xff) as u8;
    len_b[5] = ((bit_len >> 16) & 0xff) as u8;
    len_b[6] = ((bit_len >> 8) & 0xff) as u8;
    len_b[7] = (bit_len & 0xff) as u8;
    st.update(len_b[0..8]);
    var out: [32]u8;
    var i: usize = 0;
    while i < 8 {
        const w: u32 = st.h[i];
        out[i * 4]     = ((w >> 24) & 0xff) as u8;
        out[i * 4 + 1] = ((w >> 16) & 0xff) as u8;
        out[i * 4 + 2] = ((w >> 8) & 0xff) as u8;
        out[i * 4 + 3] = (w & 0xff) as u8;
        i = i + 1;
    }
    return out;
}

pub fn Sha256.reset(self: ^Sha256) -> void {
    *self = Sha256.new();
}

pub fn sha256(data: []u8) -> [32]u8 {
    var s: Sha256 = Sha256.new();
    s.update(data);
    return s.finish();
}

// ---- Primitive Hash satisfactions ----

fn hash_u64_val(H: type, v: u64, h: ^H) -> void where Hasher(H) {
    var b: [8]u8;
    b[0] = (v & 0xff) as u8;
    b[1] = ((v >> 8) & 0xff) as u8;
    b[2] = ((v >> 16) & 0xff) as u8;
    b[3] = ((v >> 24) & 0xff) as u8;
    b[4] = ((v >> 32) & 0xff) as u8;
    b[5] = ((v >> 40) & 0xff) as u8;
    b[6] = ((v >> 48) & 0xff) as u8;
    b[7] = ((v >> 56) & 0xff) as u8;
    h.write(b[0..8]);
}

pub fn hash_bool(H: type, self: &bool, h: ^H) -> void where Hasher(H) {
    var b: [1]u8;
    if *self { b[0] = 1; } else { b[0] = 0; }
    h.write(b[0..1]);
}
satisfy Hash(bool) { const hash = hash_bool; law consistent by test(sample(256)); }

fn hash_u16_val(H: type, v: u16, h: ^H) -> void where Hasher(H) {
    var b: [2]u8;
    b[0] = (v & 0xff) as u8;
    b[1] = ((v >> 8) & 0xff) as u8;
    h.write(b[0..2]);
}

fn hash_u32_val(H: type, v: u32, h: ^H) -> void where Hasher(H) {
    var b: [4]u8;
    b[0] = (v & 0xff) as u8;
    b[1] = ((v >> 8) & 0xff) as u8;
    b[2] = ((v >> 16) & 0xff) as u8;
    b[3] = ((v >> 24) & 0xff) as u8;
    h.write(b[0..4]);
}

pub fn hash_char(H: type, self: &char, h: ^H) -> void where Hasher(H) { hash_u32_val(*self as u32, h); }
satisfy Hash(char) { const hash = hash_char; law consistent by test(sample(256)); }

pub fn hash_u8(H: type, self: &u8, h: ^H) -> void where Hasher(H) {
    var b: [1]u8;
    b[0] = *self;
    h.write(b[0..1]);
}
pub fn hash_u16(H: type, self: &u16, h: ^H) -> void where Hasher(H) { hash_u16_val(*self, h); }
pub fn hash_u32(H: type, self: &u32, h: ^H) -> void where Hasher(H) { hash_u32_val(*self, h); }
pub fn hash_u64(H: type, self: &u64, h: ^H) -> void where Hasher(H) { hash_u64_val(*self, h); }
pub fn hash_usize(H: type, self: &usize, h: ^H) -> void where Hasher(H) { hash_u64_val(*self as u64, h); }

satisfy Hash(u8) { const hash = hash_u8; law consistent by test(sample(256)); }
satisfy Hash(u16) { const hash = hash_u16; law consistent by test(sample(256)); }
satisfy Hash(u32) { const hash = hash_u32; law consistent by test(sample(256)); }
satisfy Hash(u64) { const hash = hash_u64; law consistent by test(sample(256)); }
satisfy Hash(usize) { const hash = hash_usize; law consistent by test(sample(256)); }

pub fn hash_i8(H: type, self: &i8, h: ^H) -> void where Hasher(H) {
    var b: [1]u8;
    b[0] = *self as u8;
    h.write(b[0..1]);
}
pub fn hash_i16(H: type, self: &i16, h: ^H) -> void where Hasher(H) { hash_u16_val(*self as u16, h); }
pub fn hash_i32(H: type, self: &i32, h: ^H) -> void where Hasher(H) { hash_u32_val(*self as u32, h); }
pub fn hash_i64(H: type, self: &i64, h: ^H) -> void where Hasher(H) { hash_u64_val(*self as u64, h); }
pub fn hash_isize(H: type, self: &isize, h: ^H) -> void where Hasher(H) { hash_u64_val(*self as u64, h); }

satisfy Hash(i8) { const hash = hash_i8; law consistent by test(sample(256)); }
satisfy Hash(i16) { const hash = hash_i16; law consistent by test(sample(256)); }
satisfy Hash(i32) { const hash = hash_i32; law consistent by test(sample(256)); }
satisfy Hash(i64) { const hash = hash_i64; law consistent by test(sample(256)); }
satisfy Hash(isize) { const hash = hash_isize; law consistent by test(sample(256)); }

pub fn hash_str_val(a: lifetime, H: type, self: &str(a), h: ^H) -> void where Hasher(H) {
    const s: str(a) = *self;
    const len_u: u64 = s.len as u64;
    var lb: [8]u8;
    lb[0] = (len_u & 0xff) as u8;
    lb[1] = ((len_u >> 8) & 0xff) as u8;
    lb[2] = ((len_u >> 16) & 0xff) as u8;
    lb[3] = ((len_u >> 24) & 0xff) as u8;
    lb[4] = ((len_u >> 32) & 0xff) as u8;
    lb[5] = ((len_u >> 40) & 0xff) as u8;
    lb[6] = ((len_u >> 48) & 0xff) as u8;
    lb[7] = ((len_u >> 56) & 0xff) as u8;
    h.write(lb[0..8]);
    var i: usize = 0;
    var b: [1]u8;
    while i < s.len {
        b[0] = s[i];
        h.write(b[0..1]);
        i = i + 1;
    }
}
satisfy(a: lifetime) Hash(str(a)) { const hash = hash_str_val; law consistent by test(sample(256)); }

// ---- Hasher helpers ----

pub fn write_u8(H: type, h: ^H, v: u8) -> void where Hasher(H) {
    var b: [1]u8;
    b[0] = v;
    h.write(b[0..1]);
}

pub fn write_u32(H: type, h: ^H, v: u32) -> void where Hasher(H) {
    var b: [4]u8;
    b[0] = (v & 0xff) as u8;
    b[1] = ((v >> 8) & 0xff) as u8;
    b[2] = ((v >> 16) & 0xff) as u8;
    b[3] = ((v >> 24) & 0xff) as u8;
    h.write(b[0..4]);
}

pub fn write_u64(H: type, h: ^H, v: u64) -> void where Hasher(H) {
    var b: [8]u8;
    var i: usize = 0;
    while i < 8 {
        b[i] = ((v >> (i * 8)) & 0xff) as u8;
        i = i + 1;
    }
    h.write(b[0..8]);
}

pub fn write_str(H: type, h: ^H, s: str) -> void where Hasher(H) {
    write_u64(H, h, s.len as u64);
    var i: usize = 0;
    while i < s.len {
        var b: [1]u8;
        b[0] = s[i];
        h.write(b[0..1]);
        i = i + 1;
    }
}

pub fn hash_with(H: type, h: H, data: []u8) -> u64 where Hasher(H) {
    var hh: H = h;
    hh.write(data);
    return hh.finish();
}

// ---- One-shot SipHash ----

pub fn siphash24(k0: u64, k1: u64, data: []u8) -> u64 {
    var h: SipHash24 = SipHash24.new(k0, k1);
    h.write(data);
    return h.finish();
}

pub fn siphash13(k0: u64, k1: u64, data: []u8) -> u64 {
    var h: SipHash13 = SipHash13.new(k0, k1);
    h.write(data);
    return h.finish();
}

extern "C" {
    fn sc_ct_eq(a: ptr const u8, b: ptr const u8, n: usize) -> c_int;
}

// ---- Constant-time comparison ----

pub fn ct_eq(a: []u8, b: []u8) -> bool {
    if a.len != b.len { return false; }
    if a.len == 0 { return true; }
    unsafe {
        return sc_ct_eq(raw_ptr(a) as ptr const u8, raw_ptr(b) as ptr const u8, a.len) != 0;
    }
}

// ---- log_of ----

pub fn log_of(T: type, x: ref(T)) -> ByteLog where Hash(T) {
    var log: ByteLog = ByteLog.new();
    Hash.hash(ByteLog, x, ^log);
    return log;
}
