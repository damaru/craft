// source: refs/rust/src/llvm-project/clang/test/Sema/freemain.c
// tags: sema
// review: ok
// c-note: upstream runs -ffreestanding -verify and expects the error
// "non-void function does not return a value in all control paths" for
// `void *main(void *context, long size)`, because a freestanding main is an
// ordinary function. An ok_ file must be well formed, so the missing return
// is made explicit: the fall-through path returns 0. SafeC's own entry point
// must be `fn main() -> i32`, so the C main is renamed freemain_main and a
// new main is added that calls it and returns its result. `void *` values do
// not lower (local/global ptr and null to a ptr param do not lower), so
// context, the return type and allocate's result become i32 handles and size
// keeps its C type c_long; allocate is a stub returning 0. The -ffreestanding
// and -Werror=return-type flags have no SafeC equivalent and are dropped.
fn allocate(size: c_long) -> i32 { return 0; }

fn freemain_main(context: i32, size: c_long) -> i32 {
    if (context != 0) { return allocate(size); }
    return 0;
}

fn main() -> i32 {
    return freemain_main(0, 0);
}
