// source: refs/rust/src/llvm-project/clang/test/Sema/warn-uninitialized-statement-expression.c
// tags: sema warn-uninitialized
// review: ok
// c-note: upstream -Wuninitialized -verify: foo/bar/baz use var in own stmt-expr init after init(&i) (no warn), foo_bad/bar_bad use before init (warn), f passes uninit ptr a to init2 (warn). SafeC has no statement expressions (like ok_stmtexprs) and ptr params/derefs do not lower (use integers): each stmt-expr becomes sequenced stmts in a helper fn returning upstream warn count (foo=0, foo_bad=1, bar=0, bar_bad=1, baz=1, f=1). init(int*)->init_h(v) stub returns v+1 (call sequenced before read, shape kept; reading own-initialiser var before init is the warned form, made well-formed by initialising to 0 first and counting the read-before-init as 1). struct widget{int x,y} -> struct widget{x:i32,y:i32}; init2(widget*)->init2_h(w) stub taking widget by value returning widget copy with x+1 (ptr deref gap, value copy keeps init-then-read shape). bar comma (init2(&a),a) sequenced. baz nested stmt-exprs become nested value helpers (b=a read). f: struct widget*a -> i32 handle 0 (most derefs/null to ptr param do not lower), init2(a) call encodes warn. main added (C has none) checking counts.
struct widget { x: i32, y: i32 }
fn init_h(v: i32) -> i32 { return v + 1; }
fn init2_h(w: widget) -> widget { var r: widget = widget { x: w.x + 1, y: w.y }; return r; }
fn foo() -> i32 {
    var i: i32 = 0;
    var i2: i32 = init_h(i);
    var r: i32 = i2;
    if (r == -999) { return 100; }
    return 0;
}
fn foo_bad() -> i32 {
    var i: i32 = 0;
    var z: i32 = i;
    var cnt: i32 = 1;
    var i2: i32 = init_h(i);
    var r: i32 = i2;
    if (z == -999) { cnt += 100; }
    if (r == -999) { cnt += 100; }
    return cnt;
}
fn bar() -> i32 {
    var mw: widget = widget { x: 0, y: 0 };
    var mw2: widget = init2_h(mw);
    var a: widget = widget { x: 0, y: 0 };
    var a2: widget = init2_h(a);
    var last: widget = a2;
    if (mw2.x == -999) { return 100; }
    if (last.y == -999) { return 100; }
    return 0;
}
fn bar_bad() -> i32 {
    var mw: widget = widget { x: 0, y: 0 };
    var z: widget = mw;
    var cnt: i32 = 1;
    var x0: i32 = mw.x;
    var mw2: widget = init2_h(mw);
    if (z.x == -999) { cnt += 100; }
    if (x0 == -999) { cnt += 100; }
    if (mw2.y == -999) { cnt += 100; }
    return cnt;
}
fn baz() -> i32 {
    var a: widget = widget { x: 0, y: 0 };
    var b: widget = a;
    var cnt: i32 = 1;
    if (b.x == -999) { cnt += 100; }
    if (a.y == -999) { cnt += 100; }
    return cnt;
}
fn f() -> i32 {
    var a: i32 = 0;
    var cnt: i32 = 1;
    var w: widget = widget { x: a, y: 0 };
    var w2: widget = init2_h(w);
    if (w2.x == -999) { cnt += 100; }
    return cnt;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 0) { bad += 1; }
    if (foo_bad() != 1) { bad += 1; }
    if (bar() != 0) { bad += 1; }
    if (bar_bad() != 1) { bad += 1; }
    if (baz() != 1) { bad += 1; }
    if (f() != 1) { bad += 1; }
    return bad;
}
