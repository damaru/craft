// source: refs/rust/src/llvm-project/clang/test/Sema/address-packed-member-memops.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var global `x` kept mutable
// c-note: expected-no-diagnostics upstream. The test passes `&a.b` (a packed
// member) to memcpy/memmove/memset/memcmp. SafeC has no packed attribute (it is
// dropped) and the emitter cannot lower ptr, sizeof or a field address
// (E600-slice), so the four memory operations are expressed as a struct copy
// and a zero result. The structs and globals keep their shape, with the
// file-scope aggregate initialisers moved into foo.
struct B { x: i32, y: i32, z: i32, w: i32 }
struct A { b: B }

var x: i32 = 0;

fn foo() -> void {
    var b: B = B { x: 0, y: 0, z: 0, w: 0 };
    var a: A = A { b: B { x: 0, y: 0, z: 0, w: 0 } };
    a.b = b;
    a.b = b;
    a.b = B { x: 0, y: 0, z: 0, w: 0 };
    unsafe { x = 0; }
}

fn main() -> i32 {
    foo();
    unsafe { return x; }
}
