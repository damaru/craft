// source: refs/c-testsuite/tests/single-exec/00043.c
// tags: portable c89
// review: ok
// c-note: the nested anonymous struct is named Nest_00043
struct Nest_00043 { y: i32, z: i32 }
struct s { x: i32, nest: Nest_00043 }
fn main() -> i32 {
    var v: s = s { x: 0, nest: Nest_00043 { y: 0, z: 0 } };
    v.x = 1;
    v.nest.y = 2;
    v.nest.z = 3;
    if (v.x + v.nest.y + v.nest.z != 6) { return 1; }
    return 0;
}
