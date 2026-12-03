// expect: fail cancel_idempotent
// Broken variant: Cancelled{n} returns Pending{n}.
struct Order {
    tag: u8,
    n: i32,
}

fn cancel(o: Order) -> Order {
    var r: Order = o;
    if o.tag == 0 {
        r.tag = 1;
    }
    if o.tag == 1 {
        r.tag = 0;
    }
    return r;
}

law cancel_idempotent over Order {
    x.tag > 2 || (cancel(cancel(x)).tag == cancel(x).tag && cancel(cancel(x)).n == cancel(x).n)
}

fn main() -> void {
}
