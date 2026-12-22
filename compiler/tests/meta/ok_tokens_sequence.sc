// mode: run
// exit: 0
// Proposal: spec/proposals/meta-tokens-sequence-builder.md
// meta.Tokens builds hygiene-preserving syntax sequences in loops; `block!`
// wraps them in one lexical block, and empty Tokens splices contribute nothing.
use meta = include("../../std/meta.sc");

comptime fn sum_all(xs: ...expr) -> expr {
    const acc: token = quote { acc };
    var stmts = meta.Tokens.new();
    for x in xs {
        stmts.push(quote { $acc = $acc + ($x); });
    }
    if stmts.len() != xs.len { error("Tokens.len mismatch"); }
    if stmts.is_empty() != (xs.len == 0) { error("Tokens.is_empty mismatch"); }
    const sl = stmts.as_slice();
    if sl.len != xs.len { error("Tokens.as_slice length mismatch"); }
    return meta.block! {
        var $acc: i32 = 0;
        $stmts
        $acc
    };
}

comptime fn add_two() -> expr {
    const total: token = quote { total };
    var a = meta.Tokens.new();
    var b = meta.Tokens.new();
    a.push(quote { $total = $total + 1; });
    b.push(quote { $total = $total + 2; });
    a.extend(b);
    if a.len() != 2 { error("Tokens.extend length mismatch"); }
    return meta.block! {
        var $total: i32 = 0;
        $a
        $total
    };
}

comptime fn empty_block() -> expr {
    var e = meta.Tokens.new();
    if !e.is_empty() { error("new Tokens must be empty"); }
    return meta.block! {
        var t: i32 = 5;
        $e
        t
    };
}

comptime fn sum_expr(x: expr) -> expr {
    const acc: token = quote { acc };
    var stmts = meta.Tokens.new();
    stmts.push(quote { $acc = $acc + ($x); });
    return meta.block! {
        var $acc: i32 = 0;
        $stmts
        $acc
    };
}
fn add3(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

comptime fn call_args(xs: ...expr) -> expr {
    var args = meta.Tokens.new();
    for x in xs {
        args.push(quote { ($x) });
    }
    return meta.block! { add3($args) };
}

comptime fn gen_items() -> decl {
    var items = meta.Tokens.new();
    const n1: token = meta.ident("tok_a");
    const n2: token = meta.ident("tok_b");
    items.push(quote { fn $n1() -> i32 { return 4; } });
    items.push(quote { fn $n2() -> i32 { return 6; } });
    return quote { $items };
}

gen_items();


const T: i32 = sum_all(1, 2, 3, 4);
const Z: i32 = sum_all();
const A: i32 = add_two();
const E: i32 = empty_block();
const S: i32 = call_args(1, 2, 3);

fn use_local() -> i32 {
    const local: i32 = 9;
    return sum_expr(local);
}

fn main() -> i32 {
    if T != 10 { return 1; }
    if Z != 0 { return 2; }
    if A != 3 { return 3; }
    if E != 5 { return 4; }
    if use_local() != 9 { return 5; }
    if S != 6 { return 6; }
    if tok_a() + tok_b() != 10 { return 7; }
    return 0;
}
