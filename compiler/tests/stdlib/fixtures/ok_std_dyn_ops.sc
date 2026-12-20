// Runtime test for dynamic-file lowering: default Dyn locals, boxing/unboxing,
// operators, truthiness, calls, property access, and Dyn index read/write.
pragma(dynamic);
include(std/dyn.sc);
include(std/str.sc);
use io = cinclude("stdio.h");

fn add_one(args: []Dyn) -> Dyn {
    if args.len != 1 { return Dyn.nil(); }
    match args[0].try_as_i64() {
        Some(v) => { return Dyn.from_i64(v + 1); }
        None => { return Dyn.nil(); }
    }
}

fn main() -> i32 {
    var x = 5;
    var y = x + 2;
    var z = y * 3;
    var eq: bool = (z == 21);
    var neg = -z;
    var a: Dyn = "a";
    var b: Dyn = "b";
    var s = a + b;

    var m = map{ "k": 7, "nested": map{ "v": 1 } };
    m["k"] = 9;
    m["k"] += 2;
    m["nested"]["v"] = 4;

    var l = list[10, 20, 30];
    var key = 1;
    l[key] = 99;
    l[0] += 5;
    var len = l.len;

    var n: i64 = x;
    var t: str = s;
    var fnv: Dyn = Dyn.from_fn(add_one);
    var called = fnv(41);

    if x == 0 { return 1; }
    if !x { return 2; }
    if !eq { return 3; }
    if neg.as_i64() != -21 { return 4; }
    if m["k"].as_i64() != 11 { return 5; }
    if m["nested"]["v"].as_i64() != 4 { return 6; }
    if l[0].as_i64() != 15 { return 7; }
    if l[1].as_i64() != 99 { return 8; }
    if len.as_i64() != 3 { return 9; }
    if n != 5 { return 10; }
    if t != "ab" { return 11; }
    if called.as_i64() != 42 { return 12; }

    var acc = 10;
    acc += 5;
    acc -= 3;
    acc *= 2;
    acc /= 4;
    acc %= 4;
    if acc.as_i64() != 2 { return 13; }

    unsafe {
        io.printf("dyn=%lld,%d,%lld,%zu,%s,%lld\n",
                  y.as_i64() as c_longlong, eq as i32,
                  m["k"].as_i64() as c_longlong, len.as_i64() as usize,
                  t, called.as_i64() as c_longlong);
    }
    return 0;
}
