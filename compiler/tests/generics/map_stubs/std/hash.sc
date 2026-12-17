// std/hash stub for tests/generics/map_check.sh (D04).
//
// The hashing requirement and its Hasher from spec/lib/hash.md §Requirements,
// cut down to what spec/examples/map.sc and the Vec stub name.  This is not
// the library: every body is `unreachable();`.  The requirements and
// satisfactions are the spec's, verbatim except for the `Hash.consistent` law
// whose curried proposition `(holds(equals(a, b))) -> eq(...)` has no spelling
// in this front end's law grammar (tools/laws.tab marks that form blocked);
// the law keeps its name and parameter list so a satisfaction lines it.

pub requirement Hasher(H: type) {
    fn keyed(k0: u64, k1: u64) -> H;
    fn write(self: mut(H), bytes: []u8);
    fn finish(self: ref(H)) -> u64;
}

pub requirement Hash(T: type) where Eq(T) {
    fn hash(H: type, x: ref(T), h: mut(H)) where Hasher(H);
    law consistent(a: ref(T), b: ref(T)) -> holds(equals(a, b));
}

// The keyed SipHash-1-3 hasher (spec/lib/hash.md §Algorithms).  The state is
// opaque here; the three methods are the hasher's interface and its Hasher
// satisfaction.
pub struct SipHash13 { k0: u64, k1: u64, state: u64 }

pub fn SipHash13.keyed(k0: u64, k1: u64) -> SipHash13 { return unreachable(); }
pub fn SipHash13.write(self: mut(SipHash13), bytes: []u8) { unreachable(); }
pub fn SipHash13.finish(self: ref(SipHash13)) -> u64 { return self.state; }

satisfy Hasher(SipHash13) {
    const keyed = SipHash13.keyed;
    const write = SipHash13.write;
    const finish = SipHash13.finish;
}

// Hash for the integer types, with the `consistent` law assumed.  The bound
// functions write the bytes of the value to the hasher; the stub body is a
// trap.  `Hash` needs `Eq`, whose laws the prelude's integer satisfactions
// line, so each satisfaction here lines `consistent` only.
fn i32_hash(H: type, x: ref(i32), h: mut(H)) where Hasher(H) { unreachable(); }
satisfy Hash(i32) {
    const hash = i32_hash;
    law consistent by assume("stub: equal i32 values write equal bytes");
}

fn u32_hash(H: type, x: ref(u32), h: mut(H)) where Hasher(H) { unreachable(); }
satisfy Hash(u32) {
    const hash = u32_hash;
    law consistent by assume("stub: equal u32 values write equal bytes");
}

fn u64_hash(H: type, x: ref(u64), h: mut(H)) where Hasher(H) { unreachable(); }
satisfy Hash(u64) {
    const hash = u64_hash;
    law consistent by assume("stub: equal u64 values write equal bytes");
}

fn usize_hash(H: type, x: ref(usize), h: mut(H)) where Hasher(H) { unreachable(); }
satisfy Hash(usize) {
    const hash = usize_hash;
    law consistent by assume("stub: equal usize values write equal bytes");
}
