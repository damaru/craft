// source: refs/rust/src/llvm-project/clang/test/Sema/gh106576.c
// tags: sema
// review: fixed read-only global counter is const (E401)
// c-note: upstream tests a crash: statement-expression ({counter;}) on an
// _Atomic char global, and typeof(({counter;})) y = "" which clang errors on
// (ptr->int init). SafeC has no _Atomic, no statement expressions, no typeof.
// counter becomes a plain c_schar global (a value, not a ptr);
// the stmt-expr becomes a block read yielding c_schar.
// type_of_stmt_expr: the "" init has no str form in SafeC (str has no
// ==/length), so it becomes 0, keeping the shape of the clang error and
// returning y as c_schar. Mixed int arithmetic needs explicit casts (E300).
// main added (upstream has none).
const counter: c_schar = 0;

fn load_plus_one() -> c_schar {
    var v: c_schar = counter;
    return (v as i32 + 1) as c_schar;
}

fn type_of_stmt_expr() -> c_schar {
    var y: c_schar = 0;
    return y;
}

fn main() -> i32 {
    var v: c_schar = load_plus_one();
    var w: c_schar = type_of_stmt_expr();
    if (v as i32 != 1) { return 1; }
    if (w as i32 != 0) { return 2; }
    return 0;
}
