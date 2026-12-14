// source: refs/rust/src/llvm-project/clang/test/Sema/noescape.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics except the two incompatible assignments
// upstream. `noescape` is a parameter attribute that SafeC does not have, so
// it is dropped. The pointers are never dereferenced in this test, and the C
// emitter cannot lower ptr yet (E600-slice), so the int * parameters are
// lowered to i32 to keep the tested property - function-pointer type
// compatibility on assignment - runnable. The incompatible-assignment errors
// are not translated because both sides become the same SafeC function
// pointer type. The conditional operator is an if expression, and main is
// added for the run-mode area.
fn escapefunc(p: i32) -> void {}

fn noescapefunc(p: i32) -> void {}

fn func_ne(a: i32, b: i32) -> void {}

fn func_en(a: i32, b: i32) -> void {}

fn test0(c: i32) -> void {
    var escapefuncptr: (i32) -> void = escapefunc;
    escapefuncptr = noescapefunc;

    var noescapefuncptr: (i32) -> void = noescapefunc;
    noescapefuncptr = noescapefunc;

    escapefuncptr = if (c != 0) { escapefunc } else { noescapefunc };
    noescapefuncptr = if (c != 0) { escapefunc } else { noescapefunc };

    var funcptr_ee: (i32, i32) -> void = func_ne;
    var funcptr_nn: (i32, i32) -> void = func_en;
    funcptr_ee = if (c != 0) { func_ne } else { func_en };
    funcptr_nn = if (c != 0) { func_ne } else { func_en };

    escapefuncptr(0);
    noescapefuncptr(0);
    funcptr_ee(0, 0);
    funcptr_nn(0, 0);
}

fn main() -> i32 {
    test0(1);
    return 0;
}
