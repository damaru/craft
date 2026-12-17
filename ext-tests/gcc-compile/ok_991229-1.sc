// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991229-1.c
// tags: portable c89
// c-note: parse/parseStmt are mutually recursive and SafeC has no
// c-note: forward declarations, so the parseStmt-to-parse edge goes
// c-note: through the parse_fn global, set in unsafe by ejEval (the
// c-note: only entry). Both fall off the end in C; return 0 is added.
var parse_fn: (i32, i32) -> i32 = null;
fn parse_stmt(state: i32, flags: i32) -> i32 {
    var r: i32 = 0;
    unsafe {
        r = parse_fn(2, flags);
    }
    return r;
}
fn parse(var state: i32, flags: i32) -> i32 {
    match (state) {
        8 | 18 | 6 | 2 => {
            state = parse_stmt(state, flags);
        }
        default => { }
    }
    return 0;
}
fn ejEval() -> void {
    var state: i32 = 0;
    unsafe {
        parse_fn = parse;
    }
    state = parse(8, 1);
}
