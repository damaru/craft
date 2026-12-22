// q: Q138
// A wrapped form and the unwrapped form never unify (different outer
// constructors), so both satisfactions are coherent together.
struct Point { x: i32 }

fn point_equals(a: ref(Point), b: ref(Point)) -> bool {
    return a.x == b.x;
}

fn point_ref_equals(a: ref(ref(Point)), b: ref(ref(Point))) -> bool {
    return true;
}

satisfy PartialEq(Point) { const equals = point_equals; }
satisfy PartialEq(ref(Point)) { const equals = point_ref_equals; }
