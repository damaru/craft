// expect: E505 line 23
// q: Q94 Q140
// A map.sc-shaped unit whose key type satisfies Hash but not its prerequisite
// Eq: a satisfaction states every prerequisite of its requirement, and Eq(Key)
// does not hold (rules.md B.3, generics.md §4, Requirement 12).  The unit is
// self-contained (it names its own streaming Hash-shaped requirement) so the
// test does not depend on the map_stubs directory (D03/D04).
requirement KeyHasher(H: type) {
    fn finish(self: ref(H)) -> u64;
}

requirement KeyHash(T: type) where Eq(T) {
    fn hash(H: type, x: ref(T), h: mut(H)) where KeyHasher(H);
    law consistent(a: ref(T), b: ref(T)) -> holds(equals(a, b));
}

pub struct Key { id: u32 }

fn key_hash(H: type, x: ref(Key), h: mut(H)) -> void where KeyHasher(H) {
    unreachable();
}

satisfy KeyHash(Key) {
    const hash = key_hash;
    law consistent by assume("stub: equal keys write equal bytes");
}
