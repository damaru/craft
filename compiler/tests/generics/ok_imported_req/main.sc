// q: Q156
// `Q` and `R` live in lib.sc; `W` and its two satisfactions live here, the
// head type's unit (the orphan rule).  Before SW-1 the requirement crossed the
// unit boundary with no `tparam`, no `where`, no `prereq` and no `op`, so the
// satisfactions were E300 (0 parameters) and E508 (unknown operation).
include("lib.sc");

struct W { x: i32 }

fn wg(a: ref(W)) -> bool { return a.x < 0; }
fn wf(a: ref(W)) -> bool { return a.x < 0; }

satisfy Q(W) { const g = wg; }
satisfy R(W) { const f = wf; }

fn main() -> i32 { return 0; }
