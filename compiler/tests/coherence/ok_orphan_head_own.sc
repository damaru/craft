// q: Q138
// The head type of own(Point) is Point, which this unit declares, so place 2
// of the orphan rule accepts the satisfaction here.
struct Point { x: i32 }

fn point_own_equals(a: ref(own(Point)), b: ref(own(Point))) -> bool {
    return true;
}

satisfy PartialEq(own(Point)) { const equals = point_own_equals; }
