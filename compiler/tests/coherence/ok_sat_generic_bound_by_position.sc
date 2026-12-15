// q: Q175
// A generic bound function is bound by position: its own H is the operation's
// own type parameter H, so `const hash = hash_key` is accepted.
requirement Hasher(T: type) {
    fn hash(H: type, x: ref(T), h: mut(H)) -> u64;
}

struct Key { x: i32 }

fn hash_key(H: type, x: ref(Key), h: mut(H)) -> u64 { return 0; }

satisfy Hasher(Key) { const hash = hash_key; }
