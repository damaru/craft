// source: refs/rust/src/llvm-project/clang/test/Sema/attr-deprecated-message.c
// tags: sema
// review: fixed E401 migration: 5 read-only globals `should_be_unavailable`, `should_not_be_deprecated`, `c1`, ... (+2 more) became const
// c-note: upstream expects deprecation warnings (with messages) for uses of
// typedef INT1 ("Please avoid INT1") via INT1a/INT1b/should_be_unavailable/
// f2's return, of f1, of Color/c1, and of g2; INT1a itself is not deprecated
// (message does not propagate). An ok_ test must check clean: SafeC has no
// deprecated attribute, so the attribute (and its messages) are dropped and
// every typedef/var/fn is a plain declaration - INT1/INT2/INT1a/INT1b type
// aliases to i32, Color an enum with red/green/blue, should_be_unavailable /
// should_not_be_deprecated / c1 as plain vars (c1 retyped i32: an enum-typed
// global/local value is kept scalar to lower), g1/g2 plain vars, f1 the
// deprecated fn (with INT1 return = i32) and f2 plain. The fn-pointer pf
// assignment becomes a direct call to f1 (function pointers to named fns
// do not lower as values here). main is added for run mode; the C test
// has none.
type INT1 = i32;
type INT2 = INT1;
type INT1a = INT1;
type INT1b = INT1;

enum Color { red, green, blue }

const should_be_unavailable: INT1 = 1;
const should_not_be_deprecated: INT1a = 2;
const c1: i32 = Color.blue as i32;
const g1: i32 = 10;
const g2: i32 = 20;

fn f1() -> INT1 { return 5; }
fn f2() -> INT1 { return 6; }

fn func1() -> i32 {
    var via_pf: i32 = f1();
    var i_local: i32 = f2();
    return g1 + g2 + via_pf + i_local;
}

fn main() -> i32 {
    if (func1() != 41) { return 1; }
    if (should_be_unavailable + should_not_be_deprecated + c1 != 5) { return 2; }
    var c_direct: Color = Color.green;
    if ((c_direct as i32) != 1) { return 3; }
    return 0;
}
