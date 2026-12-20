// source: refs/rust/src/llvm-project/clang/test/C/C99/n782.c
// tags: conformance c99 c89
// review: ok
// c-note: upstream defines block-scoped `struct S`/`union U` inside void
// test(void) and initialises them with non-constant locals a/b (relaxed
// C99 aggregate/union initialisation; c89 warns those initialisers are
// not compile-time constants). SafeC rejects block-scoped type
// declarations (E399), so S and U move to item level with the same fields
// (union keeps x: i32 / f: f32); the local `struct S s = { a, b }` and
// `union U u = { a }` become runtime locals S { x: a, y: b } / U { x: a }
// (positional initialiser becomes named — SafeC struct literals are
// named). fn test is renamed test782 because `test` is reserved. The
// upstream test(void) result was discarded, so main() calls test782() and
// returns 0; `test` has no main upstream, so main is added for run mode.
struct S {
    x: i32,
    y: i32,
}

union U {
    x: i32,
    f: f32,
}

fn test782() -> i32 { unsafe {
    var a: i32 = 1;
    var b: i32 = 2;
    var s: S = S { x: a, y: b };
    var u: U = U { x: a };
    return s.x - a + (s.y - b) + (u.x - a);
} }

fn main() -> i32 {
    var r: i32 = test782();
    return r;
}
