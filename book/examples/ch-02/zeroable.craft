struct Header {
    magic: u32,
    flags: u16,
    len: usize,
}

fn has_flag(h: ref(Header), mask: u16) -> bool {
    return (h.flags & mask) != 0;
}

fn main() -> i32 {
    var h: Header;
    h.flags = 0x06;
    if has_flag(&h, 0x02) {
        return 0;
    }
    return 1;
}