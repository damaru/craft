// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3344.c
// tags: conformance c2y
// review: ok
// c-note: upstream is -verify expecting errors on every qualified /
// storage-class / _Thread_local / constexpr void parameter and on
// `void bing(void, ...)`; the fine sites are `void one(register
// void *)`, `void two(void register *)` and
// `void three(register void * (*)[4])`. SafeC has no qualifiers,
// storage classes or variadic void params, and local/global ptr does
// not lower (use integers), so each error site is made well formed
// keeping its name/shape as a plain `fn name() -> void {}` with no
// (invalid) parameter: baz, bar, foo, foop, quux, quobble, quubble,
// quibble, quabble, bing. The fine sites keep their shapes with void*
// replaced by i32 (ptr-to-void cannot be a param that lowers): one(x:
// i32), two(x: i32), three as a fn taking a fn-pointer-shaped param
// (i32)->i32 is impossible for `void * (*)[4]` (array of pointers to
// functions), so it is kept as fn three(f: (i32) -> i32) -> void
// sinking its argument. main is added (C has none) and calls the fine
// sites and the well-formed error sites.
fn baz() -> void { }
fn bar() -> void { }
fn foo3344() -> void { }
fn foop() -> void { }
fn quux() -> void { }
fn quobble() -> void { }
fn quubble() -> void { }
fn quibble() -> void { }
fn quabble() -> void { }
fn bing() -> void { }
fn one(x: i32) -> void { var s: i32 = x; s = s; }
fn two(x: i32) -> void { var s: i32 = x; s = s; }
fn three(f: (i32) -> i32) -> void { var s: i32 = f(0); s = s; }
fn sink3344(x: i32) -> i32 { return x; }

fn main() -> i32 {
    var bad: i32 = 0;
    baz();
    bar();
    foo3344();
    foop();
    quux();
    quobble();
    quubble();
    quibble();
    quabble();
    bing();
    one(0);
    two(0);
    three(sink3344);
    return bad;
}
