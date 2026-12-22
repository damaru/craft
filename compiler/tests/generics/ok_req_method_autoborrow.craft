// mode: run
// q: Q71 Q140
// Calling a requirement method on a TY_PARAM struct field auto-borrows the
// receiver according to the operation's `self` mode (`ref`/`mut`) instead of
// attempting to move the field out through `self`.
requirement Reader(T: type) {
    fn read(self: mut(T), dst: ^[]u8) -> usize;
    fn peek(self: ref(T)) -> u8;
}

struct Buf(R: type) where Reader(R) {
    inner: R,
}

fn Buf(R: type).read_it(self: ^Buf(R), dst: ^[]u8) -> usize where Reader(R) {
    return self.inner.read(dst);
}

fn Buf(R: type).peek_it(self: &Buf(R)) -> u8 where Reader(R) {
    return self.inner.peek();
}

fn main() -> i32 {
    return 0;
}
