// source: refs/rust/src/llvm-project/clang/test/Sema/attr-btf_type_tag.c
// tags: sema
// review: ok
// c-note: upstream (-verify) expects errors for a two-arg and a non-string
// btf_type_tag, for the second _Generic association (btf_type_tag is
// ignored during type matching, so int* duplicates tagged int*), and for
// the second overloadable bar2 definition; the rest tags pointer levels
// in types, a fn typedef, struct fields and foo1's parameter and result.
// SafeC has no btf_type_tag attribute and no _Generic, so: invalid1/
// invalid2 become plain i32 globals, g becomes an i32 descriptor for the
// four-level pointer, __fn_t/__fn2_t become fn type aliases, the struct
// fields keep their scalar values (c descriptor 0, d a long descriptor),
// foo1 takes and returns i32 descriptors (the cast to a four-level
// pointer and a[0][0]->d become a field read on the descriptor struct),
// the three _Generic globals become 0, and the two bar2 overloads
// collapse to one fn (foo2's two calls become one). main is added for run
// mode; the C test has none.
type __fn_t = (i32) -> void;
type __fn2_t = __fn_t;

struct t {
    a: i32,
    b: i32,
    c: i32,
    d: c_long
}

var invalid1: i32 = 0;
var invalid2: i32 = 0;
var g: i32 = 0;
var g1: i32 = 0;
var g2: i32 = 0;
var g3: i32 = 0;

fn foo1(a1: i32) -> i32 {
    var s: t = t { a: 0, b: 0, c: 0, d: 0 };
    return s.d as i32;
}

fn bar2(a: i32) -> void { }

fn foo2(a: i32, b: i32) -> void {
    bar2(a);
    bar2(b);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (foo1(0) != 0) { bad += 1; }
    foo2(0, 0);
    return bad;
}
