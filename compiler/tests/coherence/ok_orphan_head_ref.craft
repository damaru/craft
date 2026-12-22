// q: Q138
// The head type of ref(Point) is Point, which this unit declares, so place 2
// of the orphan rule accepts the satisfaction here.
struct Point { x: i32 }

fn point_ref_equals(a: ref(ref(Point)), b: ref(ref(Point))) -> bool {
    return true;
}

satisfy PartialEq(ref(Point)) { const equals = point_ref_equals; }
