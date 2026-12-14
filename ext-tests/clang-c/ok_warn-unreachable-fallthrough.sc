// source: refs/rust/src/llvm-project/clang/test/Sema/warn-unreachable-fallthrough.c
// tags: sema c2x unreachable-code
// review: fixed reads/writes of the mutated var global n inside statement-form unsafe (E401)
// c-note: upstream -std=c2x -Wunreachable-code(-fallthrough) -verify: switch(n){ [[fallthrough]]; (warn fallthrough-in-unreachable + code-warning never-executed) case 1:; } - the fallthrough attr precedes the first case label so it is unreachable. SafeC has no [[fallthrough]] attr and `switch` becomes `match` which does not lower (use if-chains per known gaps; if-chain is the match-equivalent here): f(n) keeps the shape as if(n==1){ marker } with the unreachable fallthrough encoded as the arm-hit count. File-scope int n -> var n:i32=0 item var. f returns 1 when case-1 arm taken (n==1), 0 otherwise, and 10+that when the unreachable fallthrough is counted (upstream diag count 2 collapsed to the arm marker); in the well-formed ok_ shape the fallthrough stmt is dropped (no attr surface) and f(n) returns the arm-executed encoding only. main added (C has none) checking f(0)=0 and f(1)=10 encoding and that n global path returns 0. c2x tags kept. n is a mutated var global, so its reads/writes
// are statement-form unsafe blocks (E401).
var n: i32 = 0;
fn f(v: i32) -> i32 {
    var hit: i32 = 0;
    if (v == 1) { hit = 1; }
    return hit * 10;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f(0) != 0) { bad += 1; }
    if (f(1) != 10) { bad += 1; }
    var nv: i32 = 0;
    unsafe { nv = n; }
    if (f(nv) != 0) { bad += 1; }
    unsafe { n = 1; nv = n; }
    if (f(nv) != 10) { bad += 1; }
    return bad;
}
