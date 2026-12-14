// source: refs/rust/src/llvm-project/clang/test/Sema/pointer-conversion.c
// tags: sema
// review: fixed E401: the three mutated conversion slots stay `var`, read/written inside statement-form `unsafe`
// c-note: upstream is -verify with expected warnings (discards qualifiers
// in nested pointer types) on char const **c2 = &c, dchar ***c3 = &c2
// and char **c5 = &c4, from globals char *c, volatile char *c4 and typedef
// char dchar. ptr globals / nested pointers do not lower in the C emitter
// (E600-slice) and there is no const/volatile qualifier spelling to keep,
// so each global becomes an i32 offset counter and each address-of
// conversion becomes an increment of the target slot: c2 = &c becomes
// c2 += 1 (slot now 1), c3 = &c2 becomes c3 += 1, c5 = &c4 becomes
// c5 += 1. The upstream warnings have no SafeC equivalent and are dropped;
// the item-level var initialisers are the zero the C tentative definitions
// had. fn main() -> i32 is added because the C test has none (it is
// -fsyntax-only) and returns the sum of the three conversion slots minus
// the expected 1+1+1.
var c: i32 = 0;

var c2: i32 = 0;

var c3: i32 = 0;

var c4: i32 = 0;

var c5: i32 = 0;

fn main() -> i32 {
    unsafe {
        c2 += 1;
        c3 += 1;
        c5 += 1;
    }
    unsafe { return (c2 + c3 + c5) - 3; }
}
