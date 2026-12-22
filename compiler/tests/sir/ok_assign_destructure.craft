// dump: sir
// q: Q36 Q124
// By-value destructuring consumes its source (`ST_CONSUME`), moves non-Copy
// parts with `SOF_DESTRUCT`, and drops unbound owner parts (`DROP_UNBOUND`).
pragma(no_copy)
struct Inner { z: i32 }

struct Outer { inner: Inner, tag: i32 }

fn part_move(o: Outer) -> i32 {
    const Outer { inner, .. } = o;
    return inner.z;
}

pragma(no_copy)
struct Point { x: i32, y: i32 }

fn whole(p: Point) -> i32 {
    const Point { x, y } = p;
    return x + y;
}

struct Holder { keep: i32, rest: Option(own(i32)) }

fn unbound(h: Holder) -> i32 {
    const Holder { keep, .. } = h;
    return keep;
}

fn main() -> i32 {
    return 0;
}
