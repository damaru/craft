// dump: sir
// q: Q83 Q124
// A guarded match arm binds and tests the guard first; the arm body's
// bindings happen only after the guard succeeds.  Side-effecting guard calls
// appear in the decision chain before the arm body.
enum Opt { None, Some(i32) }

fn pick(o: Opt) -> i32 {
    return match o {
        Opt.Some(x) if x > 0 => { x }
        Opt.Some(x) => { 0 - x }
        Opt.None => { 0 }
    };
}

fn side() -> bool {
    return true;
}

fn guarded(n: i32) -> i32 {
    return match n {
        0 if side() => { 1 }
        _ if side() => { 2 }
        default => { 3 }
    };
}

fn main() -> i32 {
    return pick(Opt.Some(1)) + pick(Opt.None) + guarded(0);
}
