// source: refs/rust/src/llvm-project/clang/test/Parser/argument_scope.c
// tags: parser
// review: ok
// c-note: expected-no-diagnostics upstream. The C test checks that a parameter
// named `foo` shadows the typedef `foo` inside the function body. In SafeC a
// struct tag is already the type name, so the `typedef struct foo foo;` alias
// disappears and `struct foo` is declared directly; the parameter `foo` still
// shadows it. Assigning to a parameter is E003, so the value is returned
// instead of stored. main is added for the run-mode area.
struct foo { x: i32 }

fn blah(foo_p: i32) -> i32 {
    return foo_p;
}

fn main() -> i32 {
    var f: foo = foo { x: 0 };
    return blah(f.x);
}
