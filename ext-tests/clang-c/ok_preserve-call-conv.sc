// source: refs/rust/src/llvm-project/clang/test/Sema/preserve-call-conv.c
// tags: sema
// review: fixed E401/ISS-173 migration: fn-pointer globals pfoo1/pboo1 stay var (const fn-pointer is E511) and their calls sit in statement-form `unsafe { }`
// c-note: upstream is a -verify matrix over __attribute__((preserve_most)) and
// __attribute__((preserve_all)): attribute-with-argument errors, incompatible
// function-pointer initialisations (cdecl/plain vs the marked type), a
// typedef'd function later redeclared with the attribute, and a warning when
// the attribute is put on a struct. SafeC has no calling-convention attributes,
// so the attributes are dropped and every function-pointer initialisation that
// upstream rejects becomes well formed with a plain fn-pointer type (pfoo2/
// pfoo3/pboo2/pboo3 all take foo/boo, as pfoo1/pboo1 do in C). The rejected
// attribute-with-argument definitions foo1/boo1 become ordinary definitions;
// the struct-with-attribute becomes a plain struct with an i32 field (empty
// structs fail). The typedef_fun_foo/typedef_fun_boo redeclarations keep one
// definition each (the unmarked typedef shape plus the body). `void *ptr`
// parameters do not lower (ptr to a param), so the pointer is an i32 descriptor.
// main is added (C had none); it calls through pfoo1/pboo1 and the typedef fns.
type typedef_fun_t = (i32) -> void;

struct type_test_foo { x: i32 }

struct type_test_boo { x: i32 }

fn foo(ptr: i32) -> void { }

fn foo1(ptr: i32) -> void { }

fn boo(ptr: i32) -> void { }

fn boo1(ptr: i32) -> void { }

fn typedef_fun_foo(x: i32) -> void { }

fn typedef_fun_boo(x: i32) -> void { }

var pfoo1: (i32) -> void = foo;

var pfoo2: (i32) -> void = foo;

var pfoo3: (i32) -> void = foo;

var pboo1: (i32) -> void = boo;

var pboo2: (i32) -> void = boo;

var pboo3: (i32) -> void = boo;

fn main() -> i32 {
    unsafe {
        pfoo1(0);
        pboo1(0);
    }
    typedef_fun_foo(0);
    typedef_fun_boo(0);
    var s1: type_test_foo = type_test_foo { x: 1 };
    var s2: type_test_boo = type_test_boo { x: 2 };
    if (s1.x + s2.x != 3) { return 1; }
    return 0;
}
