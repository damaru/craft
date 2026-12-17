// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/zero-strct-2.c
// tags: portable c89
// c-note: the anonymous empty struct is named empty_foo (a struct
// c-note: tag and a variable share one namespace, so the tag cannot
// c-note: also be foo). Taking the address of the var global foo
// c-note: is placed inside unsafe (E401 gate).
struct empty_foo { }

var foo: empty_foo = empty_foo { };

fn bar() -> ptr void {
    unsafe {
        return (&foo) as ptr void;
    }
}
