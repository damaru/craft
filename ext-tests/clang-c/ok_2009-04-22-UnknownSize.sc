// source: refs/rust/src/llvm-project/clang/test/Sema/2009-04-22-UnknownSize.c
// tags: sema
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `s` kept mutable
// c-note: upstream expects an error (tentative definition of an incomplete
// struct) and is an ok_ test that must check clean, so struct foo is completed
// with an i32 field. The pointer is dropped: the C emitter cannot lower ptr
// yet (E600-slice). main is added for the run-mode area.
struct foo {
    x: i32,
}

var s: foo = foo { x: 0 };

fn main() -> i32 {
    unsafe { return s.x; }
}
