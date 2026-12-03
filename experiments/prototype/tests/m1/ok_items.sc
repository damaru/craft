// const, struct, extern and fn items
const BUF_SIZE: u64 = 4096;
const NEG: i32 = -1;

struct Pair {
    a: i32,
    b: [BUF_SIZE]u8,
}

struct Empty {}

unsafe fn read(fd: i32, buf: ptr u8, n: u64) -> i64;
unsafe fn raw(p: ptr u8) -> void;

fn id(x: i32) -> i32 { return x; }

fn view(a: lifetime, r: ref(a, Pair)) -> slice(a, u8) {
    return r.b[0..2];
}

unsafe fn plain() -> void {}

fn nothing() -> void {
    return;
}
