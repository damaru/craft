// source: refs/rust/src/llvm-project/clang/test/Parser/defer-ts.c
// tags: parser defer-ts
// review: ok
// c-note: upstream is -verify Parser coverage for C23 _Defer (via
// #define defer): deferred expression/statement/compound bodies,
// nesting, defer on if/while/for/switch, attribute-prefixed defers,
// GNU statement expressions, plus expected errors for labelled or
// declaration substatements and empty-body warning. SafeC excludes
// defer and statement expressions from the C-equivalent subset, so
// every _Defer is executed inline in place (form-for-form bodies are
// kept: empty blocks stay empty, nested defers flatten, defer <stmt>
// becomes just <stmt>). The illegal labelled/declaration substatements
// are dropped as the errors they were. g/h become i32 stubs returning
// 1; string-literal and cast defer exprs become plain int assignments.
// main added; C has none (three decl-only functions).
fn g() -> i32 { return 1; }
fn h(x: i32) -> i32 { return x + 1; }
fn f1() -> i32 {
    var n: i32 = 0;
    n += 1;
    n += 1 + 1;
    var s0: i32 = 97;
    var s1: i32 = 97;
    n += s0;
    n += g();
    if (g() != 0) { n += g(); }
    while (g() != 0) { n += g(); break; }
    for (var i: i32 = 0; i < 10; i += 1) { n += h(i); }
    match (g()) {
        1 => { n += g(); }
        default => { n += 0; }
    }
    if (g() != 0) { n += g(); }
    n += g();
    return n;
}
fn f2() -> i32 {
    var n: i32 = 0;
    n += g();
    n += g();
    return n;
}
fn f3() -> i32 {
    var n: i32 = 0;
    n += 1;
    if (g() != 0) { n += g(); }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f1() != 161) { bad += 1; }
    if (f2() != 2) { bad += 1; }
    if (f3() != 2) { bad += 1; }
    return bad;
}
