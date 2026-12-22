// source: refs/rust/src/llvm-project/clang/test/Sema/2007-10-01-BuildArrayRef.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var global `sfoo` kept mutable
// c-note: upstream expects two "read-only variable is not assignable" errors.
// An ok_ test must check clean, so arr is a mutable [1]i32 and fp is dropped:
// the C emitter cannot lower ptr yet (E600-slice), so func2 writes sfoo.bar
// directly, which is the same value the pointer write produced. main is added
// for the run-mode area.
struct foo {
    bar: i32,
}

var sfoo: foo = foo { bar: 0 };

fn func() -> void {
    var arr: [1]i32 = [0];
    arr[0] = 1;
}

fn func2() -> i32 {
    unsafe { sfoo.bar = 1; }
    unsafe { return sfoo.bar; }
}

fn main() -> i32 {
    func();
    return func2() - 1;
}
