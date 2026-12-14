// source: refs/rust/src/llvm-project/clang/test/Parser/extension.c
// tags: parser c89
// review: ok
// c-note: upstream is a -pedantic -verify c89 parse test for the
// __extension__ marker: a top-level typedef struct and decl/expr markers
// in bar(), with one expected-warning that a bare assignment after
// __extension__ warns about long long. SafeC has no __extension__ spelling
// and no extensions diagnostic, so the markers are dropped and the shapes
// are kept plain: lldiv_t is a named struct with c_longlong fields (C
// long long), bar keeps both assignments to j (the parenthesised
// expression form and the bare form) at the same value, and the
// pedantic warning has no SafeC counterpart. The 10LL literals become a
// c_longlong local cast to i32 for j (mixed int arithmetic is E300, so
// the cast is explicit; j is plain C int). Added main for run mode
// (upstream is -fsyntax-only, no main); it calls bar and checks the
// struct fields and the assignment value via helper return.
struct lldiv_t {
    quot: c_longlong,
    rem: c_longlong,
}

fn bar() -> i32 {
    var i: c_longlong = 0;
    var j: i32 = 0;
    var ll: c_longlong = 10;
    j = ll as i32;
    j = ll as i32;
    if (i as i32 != 0) { return 1; }
    return j;
}

fn main() -> i32 {
    var d: lldiv_t = lldiv_t { quot: 3, rem: 1 };
    if ((d.quot + d.rem) as i32 != 4) { return 1; }
    if (bar() != 10) { return 2; }
    return 0;
}
