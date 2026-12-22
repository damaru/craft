// expect: E300 line 10
// q: Q175
// The operation's own parameter H is rigid in the comparison; a bound
// function fixed to i32 cannot match it.
requirement Hasher(T: type) {
    fn hash(H: type, x: ref(T), h: mut(H)) -> u64;
}
struct Key { x: i32 }
fn key_hash(x: ref(Key), h: mut(i32)) -> u64 { return 0; }
satisfy Hasher(Key) { const hash = key_hash; }
