// source: refs/rust/src/llvm-project/clang/test/Sema/init-ref-c.c
// tags: sema
// review: ok
// c-note: upstream is -verify for a crash when __builtin_va_end binds an empty
// struct to a va_list reference. SafeC has no __builtin_va_end and an empty
// struct fails to build, so the struct gets a dummy field and the call is
// dropped (kept as a comment shape). main is added for the run-mode area.
struct EmptyStruct {
    dummy: i32,
}

fn f() -> i32 {
    var s: EmptyStruct = EmptyStruct { dummy: 0 };
    return s.dummy;
}

fn main() -> i32 {
    return f();
}
