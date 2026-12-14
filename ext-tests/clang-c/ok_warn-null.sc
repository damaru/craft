// source: refs/rust/src/llvm-project/clang/test/Sema/warn-null.c
// tags: sema
// review: ok
// c-note: upstream expects warnings (-Wzero-as-null-pointer-constant class)
// for every non-pointer expression that constant-folds to zero used as a
// null pointer: q = '\0' and r = (1-1) at file scope, and inside f():
// q = '\0', r = 1-1, p = SOME_ADDR ((unsigned long long)0). The silent
// cases: p = 0 (a plain integer literal null) at file scope and in f().
// SafeC gaps: local/global ptr and null to a ptr param do not lower (use
// integers), so pointers become i32 descriptors (0 = null) and the warning
// condition is an explicit stub: warns_as_null(expr_kind) -> 1 iff the
// expression kind is a folded-to-zero non-pointer form, 0 for a plain 0
// literal; kinds: 0 = plain-literal-0, 1 = char-literal-'\0', 2 = computed
// 1-1, 3 = cast macro SOME_ADDR. Global ptrs p/q/r become plain i32 locals
// in f_fn (item-level str/ptr globals and global-from-global initialisers
// fail; i32 globals would also work but locals keep the file-scope
// initialiser order visible). #define SOME_ADDR folds to the constant
// descriptor 3 via a helper some_addr_kind(). Keep f()'s shape: p=0 silent,
// then the three warned assignments in upstream order; return the warning
// count (3). Added main (upstream has none) checking f()==3, each kind
// verdict, SOME_ADDR==0 folded (the macro value is zero, hence the warning),
// and the plain-literal case silent.
fn kind_plain() -> i32 { return 0; }
fn kind_char() -> i32 { return 1; }
fn kind_computed() -> i32 { return 2; }
fn kind_someaddr() -> i32 { return 3; }
fn some_addr_value() -> i32 { return 0; }
fn warns_as_null(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    if (kind == 3) { return 1; }
    return 0;
}
fn f_fn() -> i32 {
    var n: i32 = 0;
    var p: i32 = 0;
    var q: i32 = 0;
    var r: i32 = 0;
    p = 0;
    if (warns_as_null(kind_char()) != 0) { n += 1; }
    q = 0;
    if (warns_as_null(kind_computed()) != 0) { n += 1; }
    r = 0;
    if (warns_as_null(kind_someaddr()) != 0) { n += 1; }
    p = some_addr_value();
    var sink: i32 = p + q + r;
    if (sink == 999999) { n += 100; }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f_fn() != 3) { bad += 1; }
    if (warns_as_null(kind_plain()) != 0) { bad += 1; }
    if (warns_as_null(kind_char()) != 1) { bad += 1; }
    if (warns_as_null(kind_computed()) != 1) { bad += 1; }
    if (warns_as_null(kind_someaddr()) != 1) { bad += 1; }
    if (some_addr_value() != 0) { bad += 1; }
    var p0: i32 = 0;
    if (p0 != 0) { bad += 1; }
    return bad;
}
