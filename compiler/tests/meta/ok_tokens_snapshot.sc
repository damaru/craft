// mode: run
// exit: 0
// Tokens snapshot/value-copy isolation: a quote captures a copy of the current
// Tokens, var/assignment copying does not alias the mutable sequence.
use meta = include("../../std/meta.sc");

comptime fn snap_one() -> expr {
    const total: token = quote { total };
    var ts = meta.Tokens.new();
    ts.push(quote { $total = $total + 1; });
    const q = meta.block! {
        var $total: i32 = 0;
        $ts
        $total
    };
    ts.push(quote { $total = $total + 100; });
    return q;
}

comptime fn alias_a() -> expr {
    const total: token = quote { total };
    var a = meta.Tokens.new();
    a.push(quote { $total = $total + 1; });
    var b = a;
    b.push(quote { $total = $total + 2; });
    return meta.block! {
        var $total: i32 = 0;
        $a
        $total
    };
}

comptime fn alias_b() -> expr {
    const total: token = quote { total };
    var a = meta.Tokens.new();
    a.push(quote { $total = $total + 1; });
    var b = a;
    b.push(quote { $total = $total + 2; });
    var c = meta.Tokens.new();
    c = b;
    c.push(quote { $total = $total + 4; });
    return meta.block! {
        var $total: i32 = 0;
        $b
        $total
    };
}

comptime fn alias_c() -> expr {
    const total: token = quote { total };
    var a = meta.Tokens.new();
    a.push(quote { $total = $total + 1; });
    var b = a;
    b.push(quote { $total = $total + 2; });
    var c = meta.Tokens.new();
    c = b;
    c.push(quote { $total = $total + 4; });
    return meta.block! {
        var $total: i32 = 0;
        $c
        $total
    };
}

const S: i32 = snap_one();
const A: i32 = alias_a();
const B: i32 = alias_b();
const C: i32 = alias_c();

fn main() -> i32 {
    if S != 1 { return 1; }
    if A != 1 { return 2; }
    if B != 3 { return 3; }
    if C != 7 { return 4; }
    return 0;
}
