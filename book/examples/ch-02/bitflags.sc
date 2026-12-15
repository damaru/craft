fn pack_flags(read: bool, write: bool, exec: bool) -> u8 {
    const r: u8 = if read { 0x04 } else { 0 };
    const w: u8 = if write { 0x02 } else { 0 };
    const x: u8 = if exec { 0x01 } else { 0 };
    return (r | w) | x;
}

fn has_all(mode: u8, mask: u8) -> bool {
    return (mode & mask) == mask;
}

fn main() -> i32 {
    const mode = pack_flags(true, false, true);
    const masked = (mode & 0x05) | 0x00;
    if has_all(masked, 0x05) && !has_all(masked, 0x02) {
        return 0;
    }
    return 1;
}
