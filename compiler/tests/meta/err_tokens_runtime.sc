// expect: E608
use meta = include("../../std/meta.sc");

fn f(t: meta.Tokens) {
    const _ = t;
}

fn main() -> i32 { return 0; }
