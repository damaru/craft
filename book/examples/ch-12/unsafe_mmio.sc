var COUNTER: u32 = 0;

fn mmio_bump(reg: ptr u32) -> u32 {
    unsafe {
        const cur = volatile_read(reg);
        volatile_write(reg, cur + 1);
        COUNTER += 1;
        return cur + 1;
    }
}

fn main() -> i32 {
    var cell: [1]u32 = [41];
    const p: ptr u32 = raw_ptr(cell);
    return mmio_bump(p) as i32;
}