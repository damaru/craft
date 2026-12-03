// ok: global constants in array lengths and initializers, shadowing in nested blocks
const SIZE: u64 = 4;
const DOUBLE: u64 = SIZE * 2;

struct Buf {
    data: [DOUBLE]u8,
}

fn fill(b: mut(Buf)) -> void {
    var i: u64 = 0;
    while i < DOUBLE {
        b.data[i] = 7;
        i = i + 1;
    }
}

fn shadow() -> i32 {
    const x: i32 = 1;
    var y: i32 = 0;
    if x == 1 {
        const x: i32 = 2;
        y = x;
    }
    return y + x;
}

fn main() -> void {
    const x: i32 = shadow();
    const p: own(Buf) = alloc_own(Buf);
    fill(^p);
    free(p);
}
