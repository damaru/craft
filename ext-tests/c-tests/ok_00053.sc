// source: refs/c-testsuite/tests/single-exec/00053.c
// tags: portable c89
// review: ok
// c-note: the two different struct T declarations (one with x, one with y)
// are hoisted to item level under distinct names
struct T_00053_a { x: i32 }
struct T_00053_b { y: i32 }
fn main() -> i32 {
    var s1: T_00053_a = T_00053_a { x: 0 };
    s1.x = 1;
    {
        var s2: T_00053_b = T_00053_b { y: 0 };
        s2.y = 1;
        if (s1.x - s2.y != 0) { return 1; }
    }
    return 0;
}
