struct Buf {
    data: [64]u8,
    len: usize,
}

fn make_buf() -> own(Buf) {
    var b: own(Buf) = alloc_zeroed(Buf);
    b.len = 4;
    return b;
}

fn main() -> i32 {
    var b = make_buf();
    const raw = unbox(b);
    return raw.len as i32;
}