// expect: pass cancel_idempotent
// Order as a tag and an amount: 0 = Pending{n}, 1 = Cancelled{n}, 2 = Shipped{n}.
struct Order {
    tag: u8,
    n: i32,
}

fn cancel(o: Order) -> Order {
    var r: Order = o;
    if o.tag == 0 {
        r.tag = 1;
    }
    return r;
}

law cancel_idempotent over Order {
    x.tag > 2 || (cancel(cancel(x)).tag == cancel(x).tag && cancel(cancel(x)).n == cancel(x).n)
}

fn main() -> void {
}
