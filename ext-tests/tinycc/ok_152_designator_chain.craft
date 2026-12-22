// source: refs/tinycc/tests/tests2/152_designator_chain.c
// tags: portable c99 needs-libc
// run: g 2: 0,0 0,0 0,0 0,5 6,7 0,0
// run: h 2: 0,0 0,0 0,10 11,0 0,0 0,0
// run: k 2: 0,0 1,2 3,0 0,5 6,0 0,0
// run: y 2: 0,0 0,0 0,0 0,5 6,7 0,0
// run: z 2: 0,0 0,0 0,10 11,0 0,0 0,0
// run: w 2: 0,0 1,2 3,0 0,5 6,0 0,0
// run: v 1: 0,0 0,2 0,0
// run: m: 0 0 0 0 0 1 2 3
// run: t: 0 0 4 5
// c-note: chained designated initializers are spelled out in
// c-note: full; counts are the literal 2/1 (sizeof g / sizeof *g).
use io = cinclude("stdio.h");
struct inner_s { a: i32, b: i32 }
struct inner_t { b: i32, c: i32 }
struct S { x: [3]inner_s }
struct t_s { a: i32, s: inner_t, d: i32 }
var g_arr: [2]S = [S { x: [inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }] }, S { x: [inner_s { a: 0, b: 5 }, inner_s { a: 6, b: 7 }, inner_s { a: 0, b: 0 }] }];
var h_arr: [2]S = [S { x: [inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 10 }] }, S { x: [inner_s { a: 11, b: 0 }, inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }] }];
var k_arr: [2]S = [S { x: [inner_s { a: 0, b: 0 }, inner_s { a: 1, b: 2 }, inner_s { a: 3, b: 0 }] }, S { x: [inner_s { a: 0, b: 5 }, inner_s { a: 6, b: 0 }, inner_s { a: 0, b: 0 }] }];
fn show(n: ptr const c_char, s: ptr S, cnt: i32) -> void {
    var i: i32 = 0;
    var j: i32 = 0;
    unsafe {
        io.printf("%s %d:", n, cnt);
        for (i = 0; i < cnt; i += 1) {
            var sp: ptr S = s + i;
            for (j = 0; j < 3; j += 1) {
                io.printf(" %d,%d", (*sp).x[j].a, (*sp).x[j].b);
            }
        }
        io.printf("\n");
    }
}
fn main() -> i32 {
    var y: [2]S = [S { x: [inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }] }, S { x: [inner_s { a: 0, b: 5 }, inner_s { a: 6, b: 7 }, inner_s { a: 0, b: 0 }] }];
    var z: [2]S = [S { x: [inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 10 }] }, S { x: [inner_s { a: 11, b: 0 }, inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 0 }] }];
    var w: [2]S = [S { x: [inner_s { a: 0, b: 0 }, inner_s { a: 1, b: 2 }, inner_s { a: 3, b: 0 }] }, S { x: [inner_s { a: 0, b: 5 }, inner_s { a: 6, b: 0 }, inner_s { a: 0, b: 0 }] }];
    var v: [1]S = [S { x: [inner_s { a: 0, b: 0 }, inner_s { a: 0, b: 2 }, inner_s { a: 0, b: 0 }] }];
    var m: [2][2][2]i32 = [[[0, 0], [0, 0]], [[0, 1], [2, 3]]];
    var t: t_s = t_s { a: 0, s: inner_t { b: 0, c: 4 }, d: 5 };
    var ng: [2]c_char = ['g' as c_char, 0 as c_char];
    var nh: [2]c_char = ['h' as c_char, 0 as c_char];
    var nk: [2]c_char = ['k' as c_char, 0 as c_char];
    var ny: [2]c_char = ['y' as c_char, 0 as c_char];
    var nz: [2]c_char = ['z' as c_char, 0 as c_char];
    var nw: [2]c_char = ['w' as c_char, 0 as c_char];
    var nv: [2]c_char = ['v' as c_char, 0 as c_char];
    unsafe {
        show((&ng[0]) as ptr const c_char, (&g_arr[0]) as ptr S, 2);
        show((&nh[0]) as ptr const c_char, (&h_arr[0]) as ptr S, 2);
        show((&nk[0]) as ptr const c_char, (&k_arr[0]) as ptr S, 2);
        show((&ny[0]) as ptr const c_char, (&y[0]) as ptr S, 2);
        show((&nz[0]) as ptr const c_char, (&z[0]) as ptr S, 2);
        show((&nw[0]) as ptr const c_char, (&w[0]) as ptr S, 2);
        show((&nv[0]) as ptr const c_char, (&v[0]) as ptr S, 1);
    }
    io.printf("m: %d %d %d %d %d %d %d %d\n", m[0][0][0], m[0][0][1], m[0][1][0], m[0][1][1], m[1][0][0], m[1][0][1], m[1][1][0], m[1][1][1]);
    io.printf("t: %d %d %d %d\n", t.a, t.s.b, t.s.c, t.d);
    return 0;
}
