// source: refs/rust/src/llvm-project/clang/test/Sema/cxx-as-c.c
// tags: sema
// review: ok
// c-note: upstream (PR36157) is C++ code parsed as C: struct Foo with a
// constructor `Foo(int n) : n_(n) {}`, a `private:` label and int n, plus
// `Foo f;` in main -- both expected errors in C. An ok_ file must be well
// formed, so `private:` is dropped (SafeC fields have no access labels),
// the constructor becomes a plain stub fn foo_ctor(n: i32) -> i32 that
// returns its argument (the value the member-initializer would store;
// upstream spells the member n_ in the initializer but n in the
// declaration, and the initializer spelling is dropped), and `Foo f;`
// becomes an explicit Foo { n: 42 } local whose field is checked. main is
// kept from upstream.
struct Foo { n: i32 }

fn foo_ctor(n: i32) -> i32 {
    return n;
}

fn main() -> i32 {
    var f: Foo = Foo { n: 42 };
    var bad: i32 = 0;
    if (f.n != 42) { bad += 1; }
    if (foo_ctor(42) != 42) { bad += 1; }
    return bad;
}
