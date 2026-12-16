// q: Q199
// `typeof` in a satisfaction's bound function: a requirement operation
// declares its result as `typeof` of its own parameter (allowed by Q199,
// see ok_typeof_req_op.sc), and the satisfaction's bound functions use the
// same `typeof` form over their parameter instead of spelling the resolved
// type.  After Step 4 both sides resolve to the concrete type, so the bound
// functions match the operation signatures.
pub requirement Inc(T: type) {
    fn step(x: T) -> typeof(x);
    fn peek(x: ref(T)) -> typeof(x);
}

struct Counter { n: i32 }

fn counter_step(x: Counter) -> typeof(x) { return x; }
fn counter_peek(x: ref(Counter)) -> typeof(x) { return x; }

satisfy Inc(Counter) {
    const step = counter_step;
    const peek = counter_peek;
}

fn main() -> i32 {
    return 0;
}
