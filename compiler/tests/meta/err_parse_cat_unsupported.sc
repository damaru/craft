// expect: E605 line 7
// ISS-218: meta.parse accepts five categories; Cat.Stmts (a statement list) is
// not one of them.
use m = include("../../std/meta.sc");

comptime fn bad() -> i32 {
    const T = m.parse("const x: i32 = 1; const y: i32 = 2;", m.Cat.Stmts);
    return m.category(T) == m.Cat.Stmt;
}

const X: i32 = bad();

fn main() -> i32 {
    return X;
}
