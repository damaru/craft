// ok: arrays, slices, range indexing, field access through borrows and owned pointers
const N: u64 = 8;

struct Pair {
    a: i32,
    buf: [N]u8,
}

fn first(p: ref(Pair)) -> u8 {
    return p.buf[0];
}

fn tail(p: mut(Pair)) -> []u8 {
    return p.buf[1..N];
}

fn total(s: []u8) -> u64 {
    var sum: u64 = 0;
    var i: u64 = 0;
    while i < s.len {
        sum = sum + (s[i] as u64);
        i = i + 1;
    }
    return sum;
}

fn sub(s: []u8, lo: u64) -> []u8 {
    return s[lo..];
}

fn arr_sum(a: [4]i32) -> i32 {
    return a[0] + a[3];
}

fn pair_a(p: own(Pair)) -> i32 {
    return p.a;
}

fn main() -> void {
    const p: own(Pair) = alloc_own(Pair);
    const b: u8 = p.buf[2];
    const t: []u8 = tail(^p);
    const n: u64 = total(t);
    const s2: []u8 = sub(t, 1);
    const f: u8 = first(&p);
    free(p);
}
