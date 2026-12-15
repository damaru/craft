// mode: run
// exit: 105
// q: Q152 Q167
// ISS-669(b): spec/language.md §3.5 (Q167) says a rest parameter "is spliced
// with the sequence splices of Q152 (`$name` in a sequence position) or
// element by element", but `$xs[0]` in element position failed with
// `E604: splice $xs binds a slice value, which cannot be spliced` at
// src/ct/splice.c: the parser reads `$xs[0]` as an index of a splice
// (NK_INDEX over NK_SPLICE), so the whole `[]expr` slice was bound and
// bind_value had no CV_SLICE case.  Now `$xs[i]` splices the i-th element
// (bind_value's CV_SLICE case, scan_indexed_splice) and `$xs` in a sequence
// position still expands to every element.
//
// The macro shapes (a statement macro's call argument list, the zero-argument
// call with its `xs.len == 0` branch, and a comptime index):
//   pick(3, 4)     -> return show($xs[0], $xs[1])     -> 34
//   all(5, 6)      -> return show($xs)                -> 56
//   none()         -> xs.len == 0: return zero($xs)   -> 7
//   pick_idx(9, 8) -> $xs[i] with const i: usize = 1  -> 8
// main returns 34 + 56 + 7 + 8 = 105.
use m = include("../../std/meta.sc");

fn show(a: i32, b: i32) -> i32 { return a * 10 + b; }
fn zero() -> i32 { return 7; }

macro pick(xs: ...expr) -> stmt {
    return quote { return show($xs[0], $xs[1]); };
}

macro all(xs: ...expr) -> stmt {
    return quote { return show($xs); };
}

macro none(xs: ...expr) -> stmt {
    if xs.len == 0 { return quote { return zero($xs); }; }
    return quote { return show($xs[0], $xs[1]); };
}

macro pick_idx(xs: ...expr) -> expr {
    const i: usize = 1;
    return quote { $xs[i] };
}

fn a() -> i32 { pick(3, 4); return 0; }
fn b() -> i32 { all(5, 6); return 0; }
fn c() -> i32 { none(); return 0; }
fn d() -> i32 { return pick_idx(9, 8); }

fn main() -> i32 {
    return a() + b() + c() + d();
}
