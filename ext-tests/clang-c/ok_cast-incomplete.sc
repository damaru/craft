// source: refs/rust/src/llvm-project/clang/test/Sema/cast-incomplete.c
// tags: sema
// review: fixed read the a/b struct and union globals in a statement-form `unsafe` block (ISS-173 E401)
// c-note: upstream (-verify, PR5692) forward-declares `enum x`, `struct y`
// and `union z` and expects "cast to incomplete type" errors for (enum x)1,
// (struct y)a, (union z)b and (union z)1. SafeC has no forward/incomplete
// types and an ok_ file must be well formed, so each incomplete type is given
// a minimal complete stand-in (enum Xe, struct Ys with a dummy field, union
// Zu with a dummy field; enum-typed fields fail so the dummy is i32) and the
// four error casts become well-formed constructions of those completed types
// from the same operands: 1 -> Xe.xa, a -> Ys { dummy: a.dummy }, b -> Zu
// built from b.dummy, 1 -> Zu { dummy: 1 }. The extern globals a/b keep their
// names (a and b) with completed types. main is added for the run-mode area
// (upstream has no main).
enum Xe { xa, xb }

struct Ys { dummy: i32 }

union Zu { dummy: i32 }

var a: Ys = Ys { dummy: 1 };

var b: Zu = Zu { dummy: 2 };

fn foo() -> void { unsafe {
    var v1: Xe = Xe.xa;
    var v2: Ys = Ys { dummy: 0 };
    var v3: Zu = Zu { dummy: 0 };
    // the `a`/`b` globals are only readable inside `unsafe` (ISS-173); a const
    // struct literal is E511, so read them into the locals here.
    unsafe {
        v2 = Ys { dummy: a.dummy };
        v3 = Zu { dummy: b.dummy };
    }
    var v4: Zu = Zu { dummy: 1 };
    var sink: i32 = (v1 as i32) + v2.dummy + v3.dummy + v4.dummy;
    sink = sink;
} }

fn main() -> i32 {
    foo();
    return 0;
}
