// mode: run
// q: Q135 Q154
// `dyn_mut(a, R)` and `dyn_ref(a, R)` elaborate in struct fields and
// signatures, and a generic `mut(a, W) where R(W)` coerces to `dyn_mut(a, R)`.
requirement Sink(T: type) {
    fn put(self: mut(T), b: []u8) -> usize;
}

requirement Source(T: type) {
    fn get(self: ref(T)) -> usize;
}

struct Out(a: lifetime) {
    sink: dyn_mut(a, Sink),
}

struct In(a: lifetime) {
    src: dyn_ref(a, Source),
}

fn Out(a: lifetime).from(W: type, w: mut(a, W)) -> Out(a) where Sink(W) {
    return Out { sink: w };
}

fn Out(a: lifetime).send(self: ^Out(a), b: []u8) -> usize {
    return self.sink.put(b);
}

fn In(a: lifetime).read(self: &In(a)) -> usize {
    return self.src.get();
}

fn main() -> i32 {
    return 0;
}
