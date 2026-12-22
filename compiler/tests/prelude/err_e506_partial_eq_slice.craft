// expect: E506 line 11
// q: Q94
// The prelude satisfies PartialEq([]T) for every T where PartialEq(T): a
// user `satisfy PartialEq([]Point)` overlaps it, so E506 (H.2).
struct Point { x: i32 }

fn eq_points(a: ref([]Point), b: ref([]Point)) -> bool {
    return true;
}

satisfy PartialEq([]Point) { const equals = eq_points; }
