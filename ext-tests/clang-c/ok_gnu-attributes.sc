// source: refs/rust/src/llvm-project/clang/test/Sema/gnu-attributes.c
// tags: sema attributes
// review: fixed added main and read each global inside unsafe (E401)
// c-note: expected-no-diagnostics upstream: the C test checks the placement of
// GNU attributes (used, address_space) on declarations and types. SafeC has no
// GNU attributes, so they are dropped and each declaration keeps its object:
// struct s foo, struct s *bar, struct s *baz and struct s *quux. The empty
// struct is kept empty. main added (upstream has none) and reads each
// object inside `unsafe` (a `var` global needs it, ISS-173).
struct s { }

var foo: s = s { };

var bar: ptr s = null;

var baz: ptr s = null;

var quux: ptr s = null;

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe {
        var p: ptr s = (&foo) as ptr s;
        if (p == null) { bad += 1; }
        if (bar != null) { bad += 1; }
        if (baz != null) { bad += 1; }
        if (quux != null) { bad += 1; }
    }
    return bad;
}
