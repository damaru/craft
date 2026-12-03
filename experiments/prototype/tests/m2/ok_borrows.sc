// ok: shared and exclusive borrows, reborrows, const owned pointers passed exclusively
struct Node {
    val: i64,
}

fn read_val(n: ref(Node)) -> i64 {
    return n.val;
}

fn set_val(n: mut(Node), v: i64) -> void {
    n.val = v;
}

fn reborrow(n: mut(Node)) -> i64 {
    return read_val(&n);
}

fn get_ref(p: ref(Node)) -> ref(Node) {
    return p;
}

fn peek(x: ref(i64)) -> i64 {
    return *x;
}

fn main() -> void {
    const p: own(Node) = alloc_own(Node);
    var local: i64 = 1;
    set_val(^p, 5);
    const v: i64 = read_val(&p);
    const r: i64 = reborrow(^p);
    const same: ref(Node) = get_ref(&p);
    local = local + 1;
    const q: i64 = peek(&local);
    set_val(^p, local);
    free(p);
}
