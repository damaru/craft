// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr115033.c
// tags: portable c89 needs-libc gcc-ext
// c-note: struct func/mapped_iterator become func_s/mapped_s; dereferences
// c-note: through ptr copies are in unsafe; &t.F becomes (&t.f); the
// c-note: unreachable __builtin_trap becomes abort and __builtin_exit
// c-note: becomes exit; noinline dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct func_s { a: ptr i32 }
struct mapped_s { f: func_s }
fn ff(t: ptr func_s) -> void {
    var tp: ptr func_s = t;
    unsafe {
        var ap: ptr i32 = (*tp).a;
        *ap = 0;
    }
}
fn map_iterator(fv: func_s) -> mapped_s {
    var t: mapped_s = mapped_s { f: fv };
    return t;
}
fn map_to_vector(fp: ptr func_s) -> void {
    var pp: ptr func_s = fp;
    var fv: func_s = func_s { a: null };
    unsafe {
        fv = *pp;
    }
    var t: mapped_s = map_iterator(fv);
    ff((&t.f) as ptr func_s);
}
fn main() -> i32 {
    var ris: i32 = 1;
    var t: func_s = func_s { a: (&ris) as ptr i32 };
    map_to_vector((&t) as ptr func_s);
    if (ris != 0) {
        abort();
    }
    exit(0);
    return 0;
}
