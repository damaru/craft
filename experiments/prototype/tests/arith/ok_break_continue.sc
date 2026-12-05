// expect: ok
// grammar.md 2.6 (G6): unlabelled break and continue in while and for, also through a match arm
// (the C switch must not swallow the break), and a function body's tail expression as its value.
fn first_multiple(n: i32, k: i32) -> i32 {
    var i: i32 = n;
    while i < 1000 {
        if i % k == 0 {
            break;
        }
        i += 1;
    }
    i
}

fn sum_odd_until(limit: i32) -> i32 {
    var s: i32 = 0;
    for i in 0..100 {
        if i >= limit {
            break;
        }
        if i % 2 == 0 {
            continue;
        }
        s += i;
    }
    s
}

fn through_match(n: i32) -> i32 {
    var c: i32 = 0;
    var i: i32 = 0;
    while i < n {
        i += 1;
        match i {
            2 => {
                continue;
            }
            5 => {
                break;
            }
            default => {
                c += 10;
            }
        }
        c += 1;
    }
    c
}

fn nested(n: i32) -> i32 {
    var hits: i32 = 0;
    for i in 0..n {
        var j: i32 = 0;
        while j < n {
            j += 1;
            if j > i {
                break;
            }
            hits += 1;
        }
        if i == 3 {
            continue;
        }
        hits += 100;
    }
    hits
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    if first_multiple(10, 7) != 14 {
        return 1;
    }
    if sum_odd_until(8) != 16 {
        return 2;
    }
    if through_match(10) != 33 {
        return 3;
    }
    if nested(5) != 410 {
        return 4;
    }
    return 0;
}
