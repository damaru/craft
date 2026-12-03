// expect: ok
// R4-03 (spec 4.8): in-range values truncate toward zero and do not trap; the bounds are reachable
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    if (3.9 as i32) != 3 {
        return 1;
    }
    if ((0.0 - 3.9) as i32) != -3 {
        return 2;
    }
    if ((0.0 - 0.9) as i32) != 0 {
        return 3;
    }
    var a: f64 = 255.9;
    if (a as u8) != 255 {
        return 4;
    }
    var b: f64 = 2147483647.5;
    if (b as i32) != 2147483647 {
        return 5;
    }
    var c: f64 = -2147483648.0;
    if (c as i32) != -2147483648 {
        return 6;
    }
    var d: f64 = 9.0e18;
    if (d as i64) != 9000000000000000000 {
        return 7;
    }
    var e: f64 = 1.8e19;
    if (e as u64) != 18000000000000000000 {
        return 8;
    }
    var s: f32 = 200.5;
    if (s as u8) != 200 {
        return 9;
    }
    var z: f64 = 0.0 - 0.5;
    if (z as u8) != 0 {
        return 10;
    }
    return 0;
}
