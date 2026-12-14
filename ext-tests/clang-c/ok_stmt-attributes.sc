// source: refs/rust/src/llvm-project/clang/test/Parser/stmt-attributes.c
// tags: parser
// review: fixed E401 migration: 2 read-only globals `fptr_sa`, `i_sa` became const
// c-note: upstream is a Parser -verify file for GNU statement
// attributes: empty/noreturn/unused/visibility/carries_dependency/
// fastcall/noinline/weakref on blocks, if/for/do/while/switch/case/
// default/break/continue/goto/label/return (mostly expected-errors
// cannot-be-applied-to-a-statement, unknown_attribute/uuid warnings),
// `foo`: nomerge on calls (with empty-attr() and unused,nomerge
// expected-errors expected-identifier-or-'(', nomerge(1,2) takes-no-
// arguments error, nomerge on non-call assignment warning, nomerge on
// label expected-error), and file-scope nomerge on fptr decl, on int i
// (ignored warning) and on struct buz (expected-error). SafeC has no
// __attribute__ syntax and no statement attributes: every attribute
// drops, keeping the underlying statement well formed. goto/labels in
// C become labelled loops (goto here/there rewritten as break to a
// labelled while, noted) since goto is E399; switch becomes if-chains
// (`match` does not lower, use if-chains); do-while becomes a
// while(true){...if(!cond)break} loop; for(;;) becomes a bounded
// for kept shape-wise with a counter and break. foo(i) keeps: empty
// block, if(0), one-iteration for, do-while(0), while(0), switch
// arms 0/default/break as if/print flags, labelled break for the
// gotos, return replaced by a trailing counter (noreturn error forms
// become plain statements kept well formed - their error is the
// diagnostic under test upstream, dropped here), and a final return
// of the accumulated count via foo_sa(i) helper returning i32 (foo
// itself kept as fn returning i32 instead of void so main can check;
// say so). bar() becomes a stub fn; foobar keeps nomerge call shapes
// as plain calls (empty-attr(()) and nomerge(1,2) error forms folded
// to plain calls), x=10 kept with a counter, label:bar() becomes a
// plain call. fptr becomes an i32 fn-ptr-descriptor global (fn-ptr
// globals do not lower as calls; kept as i32), i a plain i32 global,
// struct buz an empty-struct replacement with a dummy i32 field
// (empty structs fail, field added). main added (C has none).
struct Buz_sa {
    dummy: i32,
}

const fptr_sa: i32 = 0;
const i_sa: i32 = 0;

fn bar_sa() -> void { }

fn foo_sa(i: i32) -> i32 {
    var n: i32 = 0;
    { }
    if (1 != 1) { }
    var k: i32 = 0;
    for (k = 0; k < 1; k += 1) { n += 1; }
    var go: i32 = 1;
    while (go != 0) { go = 0; n += 1; }
    while (1 != 1) { }
    if (i == 0) { n += 1; }
    var reached: i32 = 0;
    here_sa: while (reached == 0) { reached = 1; break here_sa; }
    n += reached;
    var there_sa: i32 = 0;
    there_loop: while (there_sa == 0) { there_sa = 1; break there_loop; }
    n += there_sa;
    return n + i;
}

fn foobar_sa() -> i32 {
    var n: i32 = 0;
    bar_sa();
    bar_sa();
    bar_sa();
    bar_sa();
    var x: i32 = 0;
    x = 10;
    if (x != 10) { n += 1; }
    bar_sa();
    return n + x;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo_sa(0) != 5) { bad += 1; }
    if (foobar_sa() != 10) { bad += 1; }
    var bz: Buz_sa = Buz_sa { dummy: 0 };
    if (bz.dummy != 0) { bad += 1; }
    if (fptr_sa != 0) { bad += 1; }
    if (i_sa != 0) { bad += 1; }
    return bad;
}
