// source: refs/rust/src/llvm-project/clang/test/Sema/member-reference.c
// tags: sema
// review: ok
// c-note: upstream f() and g() use array->field (s->i on struct simple s[1],
// s->x/s->z on struct S s[1]; C decays the array to a pointer), which is
// well formed there, and PR17762 expects an error for c->i on a struct value
// (suggesting '.'). Arrays of struct / ptr derefs do not lower, so the
// [1] arrays become a plain struct local and -> becomes '.'; the typedef
// alias x in struct S becomes a plain i32 field z. PR17762 becomes the
// well-formed '.' form. main is added; the C test has none.
struct simple { i: i32 }
struct S { x: i32, z: i32 }

fn f() -> i32 {
    var s: simple = simple { i: 0 };
    s.i = 1;
    return s.i;
}

fn g() -> i32 {
    var s: S = S { x: 0, z: 0 };
    s.x = 1;
    s.z = 2;
    return s.x + s.z;
}

fn PR17762(c: simple) -> i32 { return c.i; }

fn main() -> i32 {
    var bad: i32 = 0;
    var c0: simple = simple { i: 7 };
    if (f() != 1) { bad += 1; }
    if (g() != 3) { bad += 1; }
    if (PR17762(c0) != 7) { bad += 1; }
    return bad;
}
