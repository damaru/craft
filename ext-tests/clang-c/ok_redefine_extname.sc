// source: refs/rust/src/llvm-project/clang/test/Sema/redefine_extname.c
// tags: sema pragmas
// review: ok
// c-note: upstream expects a warning that `#pragma redefine_extname` is
// applicable only to external declarations, and an error that
// `unsigned __int128_t;` redefines an existing symbol as a different kind.
// SafeC has no redefine_extname pragma and no __int128_t type, and an ok_
// file must check and run, so both ill-formed/external-only decls are kept
// in shape with distinct SafeC names: foo_static is a plain fn (internal
// linkage pragma dropped), and __int128_t is replaced by a distinct type
// alias u128_t (there is no 128-bit int type to collide with). The warning
// and error themselves are not reproduced. fn main added (the C test has
// none) returning foo_static() so exit status is 0.
type u128_t = c_ulonglong;

fn foo_static() -> i32 {
    return 1;
}

fn main() -> i32 {
    var n: i32 = foo_static();
    return n - 1;
}
