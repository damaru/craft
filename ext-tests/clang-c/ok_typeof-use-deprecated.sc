// source: refs/rust/src/llvm-project/clang/test/Sema/typeof-use-deprecated.c
// tags: sema
// review: fixed E401 migration: 8 mutated globals kept `var`, all of main's accesses wrapped in one statement-form `unsafe { ... }` block
// c-note: upstream only checks `deprecated` attribute warnings triggered by
// naming a deprecated type through `typeof(x)`. SafeC has no attributes and
// no `typeof`, so each `typeof(e) v;` becomes a `var` of the named item's
// SafeC type (`typeof(x) y` -> `var y: S`, `typeof(u) z` -> `Un`,
// `typeof(e) w` -> `E`), the deprecated typedefs `bar`/`T` are dropped in
// favour of the underlying structs (foo/gorf), and the `deprecated`
// attributes are dropped. Upstream's `main` becomes `deprecated_main` and is
// called from the added run-mode main.
struct S { a: i32 }
union Un { a: i32 }
enum E { one }
struct foo { x: i32 }
struct gorf { x: i32 }

var x: S = S { a: 0 };
var y: S = S { a: 0 };
var u: Un = Un { a: 0 };
var z: Un = Un { a: 0 };
var e: E = E.one;
var w: E = E.one;
var x1: foo = foo { x: 0 };
var t: gorf = gorf { x: 0 };

fn deprecated_main() -> i32 {
    var yy: foo = foo { x: 0 };
    return yy.x;
}

fn wee() -> i32 {
    var yy: gorf = gorf { x: 0 };
    return yy.x;
}

fn main() -> i32 {
    var sum: i32 = 0;
    unsafe {
        x.a = 1;
        y.a = 2;
        u.a = 3;
        z = u;
        e = E.one;
        w = e;
        x1.x = 4;
        t.x = 5;
        sum = x.a + y.a + u.a + z.a + (e as i32) + (w as i32) + x1.x + t.x;
    }
    return sum - 18 + deprecated_main() + wee();
}
