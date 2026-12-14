// source: refs/rust/src/llvm-project/clang/test/Sema/transparent-union-pointer.c
// tags: sema
// review: ok
// c-note: upstream (expected-no-diagnostics) declares a transparent_union
// __WAIT_STATUS { union wait *__uptr; int *__iptr; } and
// extern int wait(__WAIT_STATUS), called as wait(&status) from
// fastcgi_cleanup. SafeC has no transparent unions or overloading of ptr
// params: local/global ptr, most derefs and null-&addr do not lower (use
// integers), and a union of ptr fields cannot lower, so __WAIT_STATUS is
// an i32 descriptor (the int* seen through the union), wait takes/returns
// i32, and fastcgi_cleanup(status) copies its param to a local and returns
// it (assigning to a param is E003, return instead) instead of taking &.
// `wait` name kept (stub fn, no extern needed). Added fn main() -> i32
// (upstream has none) calling fastcgi_cleanup(0) via wait and checking 0.
fn wait_fn(desc: i32) -> i32 { return desc; }
fn fastcgi_cleanup(v: i32) -> i32 {
    var status: i32 = v;
    return wait_fn(status);
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (fastcgi_cleanup(0) != 0) { bad += 1; }
    if (wait_fn(5) != 5) { bad += 1; }
    return bad;
}
