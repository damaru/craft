// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-requires-library-error.c
// tags: sema
// review: ok
// c-note: upstream expects errors for the big struct store/load on
// i686-apple-darwin9 (no runtime support for the 128-int atomic); the small
// struct forms are accepted. An ok_ test must check clean, so the big-struct
// atomic calls are dropped and the accepted small-struct shape is kept.
// SafeC has no _Atomic and no __atomic_store/__atomic_load builtins: the
// stores/loads become plain struct assignments. `struct foo` keeps one
// scalar field (its 128 ints are the point of the upstream error) and
// `struct bar`'s char[3] becomes three scalar c_char fields because a
// struct-of-array field initialized with a literal does not lower
// ("array initialized from non-constant array expression"); the three
// fields are named c0/c1/c2. main is added for run mode (the C test has
// no main). The memory-order argument 5 is dropped with the builtins.
struct foo { big: i32 }
struct bar { c0: c_char, c1: c_char, c2: c_char }

fn structAtomicStore() -> i32 {
    var f: foo = foo { big: 0 };
    var big_atomic: foo = foo { big: 0 };
    big_atomic = f;
    var b: bar = bar { c0: 0, c1: 0, c2: 0 };
    var small_thing: bar = bar { c0: 0, c1: 0, c2: 0 };
    small_thing = b;
    var big_thing: foo = foo { big: 0 };
    big_thing = f;
    return big_atomic.big + big_thing.big;
}

fn structAtomicLoad() -> i32 {
    var big_atomic: foo = foo { big: 7 };
    var f: foo = big_atomic;
    var b: bar = bar { c0: 0, c1: 0, c2: 0 };
    var small_thing: bar = bar { c0: 0, c1: 0, c2: 0 };
    b = small_thing;
    var big_thing: foo = foo { big: 3 };
    f = big_thing;
    return f.big;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (structAtomicStore() != 0) { bad += 1; }
    if (structAtomicLoad() != 3) { bad += 1; }
    return bad;
}
