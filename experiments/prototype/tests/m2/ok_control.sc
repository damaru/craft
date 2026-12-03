// ok: while, if and else if, match with negative patterns, bool logic
struct Counter {
    hits: i32,
}

fn classify(n: i64) -> i32 {
    match n {
        -1 => { return 0 - 1; }
        0 => { return 0; }
        1 => { return 1; }
        default => { return 2; }
    }
}

fn loop_sum(limit: u32) -> u32 {
    var i: u32 = 0;
    var total: u32 = 0;
    while i < limit {
        if i == 3 {
            total = total + 10;
        } else if i > 3 && !(i == 5) {
            total += 1;
        } else {
            total -= 0;
        }
        i = i + 1;
    }
    return total;
}

fn bump(c: mut(Counter)) -> void {
    c.hits = c.hits + 1;
}

fn flag(b: bool) -> bool {
    var out: bool = false;
    if b || !out {
        out = true;
    }
    return out == true;
}

fn main() -> void {
    const a: i32 = classify(-1);
    const s: u32 = loop_sum(10);
    const p: own(Counter) = alloc_own(Counter);
    bump(^p);
    free(p);
    const ok: bool = flag(a == 0);
}
