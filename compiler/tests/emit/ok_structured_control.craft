// q: Q83
// Structured control flow: if/else, while, for ranges, short-circuit
// conditions and loop increments keep their source semantics.
// run: 16 8 12 10 1 1 0
use io = cinclude("stdio.h");

fn sum_while(n: i32) -> i32 {
    var s: i32 = 0;
    var i: i32 = 0;
    while i < n {
        if i % 2 == 0 {
            s = s + i;
        } else {
            s = s + 1;
        }
        i = i + 1;
    }
    return s;
}

fn sum_for(n: i32) -> i32 {
    var s: i32 = 0;
    for i in 0..n {
        if i == 2 {
            continue;
        }
        if i == 5 {
            break;
        }
        s = s + i;
    }
    return s;
}

fn logic(a: i32, b: i32, c: i32) -> i32 {
    var r: i32 = 0;
    if a < b && b < c || c == 0 {
        r = 1;
    } else {
        r = 2;
    }
    return r;
}

fn main() -> i32 {
    var x: i32 = sum_while(8);
    var y: i32 = sum_for(10);
    var z: i32 = logic(1, 2, 3) * 10 + logic(3, 2, 1);
    var w: i32 = logic(0, 0, 0) * 10;
    var neg: i32 = -5;
    var bits: i32 = ~0;
    io.printf("%d %d %d %d %d %d %d\n", x, y, z, w + 0, logic(1, 2, 0),
              logic(2, 1, 0), neg + 5 + (bits + 1));
    return 0;
}
