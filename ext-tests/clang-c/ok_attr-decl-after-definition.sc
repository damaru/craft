// source: refs/rust/src/llvm-project/clang/test/Sema/attr-decl-after-definition.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var global `bar` kept mutable; earlier review: foo kept its C void return instead of returning 0
// c-note: upstream expects warnings (attribute decl after a definition must
// precede it: foo constructor, bar used+visibility, zed visibility,
// zed3 packed) and one error (zed4 visibility does not match previous).
// An ok_ test must check clean: SafeC has no attributes, no redeclarations
// and no visibility, so each name collapses to one well-formed definition
// (foo one empty fn, bar one var, zed..zed4 one struct each with a scalar
// field since empty structs fail). The matching-attribute repeats that
// upstream accepts silently (foo unused, bar weak) carry no information
// once attributes are dropped. main is added for run mode; the C test
// has none.
struct zed { x: i32 }
struct zed2 { x: i32 }
struct zed3 { x: i32 }
struct zed4 { x: i32 }

var bar: i32 = 0;

fn foo() -> void {
}

fn main() -> i32 {
    var a: zed = zed { x: 1 };
    var b: zed2 = zed2 { x: 2 };
    var c: zed3 = zed3 { x: 3 };
    var d: zed4 = zed4 { x: 4 };
    unsafe { bar = a.x + b.x + c.x + d.x; }
    unsafe { if (bar != 10) { return 1;  }}
    foo();
    return 0;
}
