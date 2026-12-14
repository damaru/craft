// source: refs/rust/src/llvm-project/clang/test/Sema/type-dependent-attrs.c
// tags: sema
// review: ok
// c-note: upstream only exercises clang's C23 `[[gnu::cleanup(close)]]`
// attribute: `close` takes `typeof(open()) *` (aka `int *`), so it may guard
// an `int`/`auto` local but is incompatible with `float *`, which is the
// file's single expected-error. SafeC has no cleanup attributes and no
// `typeof`, and a local/global `ptr` does not lower (E600-slice), so `close`
// takes an `i32` descriptor and returns it unchanged, the attributed locals
// become plain `var`s holding `open()`'s result, and the incompatible
// `float` declaration is kept well formed as an `i32` local (upstream expects
// an error there, so an ok_ file must not reproduce it). `auto` becomes
// `i32`. main is added for the run-mode area and returns 0 only when both
// guarded values are 0 once `close` has been called on copies of them.

fn open() -> i32 {
    return 0;
}

fn close(p: i32) -> i32 {
    return p;
}

fn cleanup_attr() -> i32 {
    var fd_int: i32 = open();
    var fd_auto: i32 = open();
    var fd_invalid: i32 = open();
    return close(fd_int) + close(fd_auto) + close(fd_invalid);
}

fn main() -> i32 {
    return cleanup_attr();
}
