// q: Q138
// The head type of [2]Point is Point, which this unit declares, so place 2
// of the orphan rule accepts the satisfaction here.
struct Point { x: i32 }

fn point_arr_equals(a: ref([2]Point), b: ref([2]Point)) -> bool {
    return true;
}

satisfy PartialEq([2]Point) { const equals = point_arr_equals; }
