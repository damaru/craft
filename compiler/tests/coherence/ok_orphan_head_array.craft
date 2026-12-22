// q: Q138
// The head type of [2]Point is Point, which this unit declares, so place 2
// of the orphan rule accepts the satisfaction here.
//
// The requirement is a user one: a satisfaction of the prelude's PartialEq for
// [2]Point would overlap the prelude's generic PartialEq([n]T) (E506, H.2).
requirement Mark(T: type) {
    fn mark(self: ref(T)) -> i32;
}

struct Point { x: i32 }

fn point_arr_mark(a: ref([2]Point)) -> i32 {
    return a[0].x;
}

satisfy Mark([2]Point) { const mark = point_arr_mark; }
