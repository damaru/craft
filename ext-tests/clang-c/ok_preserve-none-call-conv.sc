// source: refs/rust/src/llvm-project/clang/test/Sema/preserve-none-call-conv.c
// tags: sema
// review: fixed E401/ISS-173 migration: fn-pointer global pboo1 stays var and its call sits in statement-form `unsafe { }`
// c-note: upstream is the preserve_none twin of preserve-call-conv.c: an
// attribute-with-argument error, incompatible function-pointer initialisations
// (cdecl/plain vs the marked type), a typedef'd function later redeclared with
// the attribute, and a warning when the attribute is put on a struct. SafeC has
// no calling-convention attributes, so they are dropped and every rejected
// function-pointer initialisation becomes well formed with a plain fn-pointer
// type (pboo2/pboo3 take boo, as pboo1 does in C). The rejected
// attribute-with-argument definition boo1 becomes an ordinary definition; the
// struct-with-attribute becomes a plain struct with an i32 field (empty structs
// fail). typedef_fun_boo keeps one definition (the unmarked typedef shape plus
// the body). `void *ptr` parameters do not lower (ptr to a param), so the
// pointer is an i32 descriptor. main is added (C had none).
type typedef_fun_t = (i32) -> void;

struct type_test_boo { x: i32 }

fn boo(ptr: i32) -> void { }

fn boo1(ptr: i32) -> void { }

fn typedef_fun_boo(x: i32) -> void { }

var pboo1: (i32) -> void = boo;

var pboo2: (i32) -> void = boo;

var pboo3: (i32) -> void = boo;

fn main() -> i32 {
    unsafe { pboo1(0); }
    typedef_fun_boo(0);
    var s: type_test_boo = type_test_boo { x: 5 };
    if (s.x != 5) { return 1; }
    return 0;
}
