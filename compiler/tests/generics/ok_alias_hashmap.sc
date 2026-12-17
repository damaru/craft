// q: Q175 Q156 Q97
// D13: a transparent generic alias `type Map(K, V) = HashMap(K, V, SipHash13)`
// (spec/language.md §6.7, Q175; spec/generics.md §3): `Map(u32, u32).new(...)`
// and `m.get(&k)` look the methods up on HashMap with the alias's arguments
// substituted, and the alias target is checked through the D04 std/hash stub.
include("map_stubs/std/hash.sc");

pub struct HashMap(K: type, V: type, H: type) where Hash(K), Hasher(H) {
    key: K,
    value: V,
}

pub fn HashMap(K: type, V: type, H: type).new(k: K, v: V) -> HashMap(K, V, H)
    where Hash(K), Hasher(H)
{
    return HashMap(K, V, H) { key: k, value: v };
}

pub fn HashMap(K: type, V: type, H: type).get(self: ref(HashMap(K, V, H)), k: ref(K)) -> V
    where Hash(K), Hasher(H), Copy(V)
{
    return self.value;
}

type Map(K: type, V: type) = HashMap(K, V, SipHash13);

fn demo() -> u32 {
    var m = Map(u32, u32).new(7, 42);
    return m.get(&7);
}

fn main() -> i32 {
    return 0;
}
