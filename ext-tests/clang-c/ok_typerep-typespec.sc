// source: refs/rust/src/llvm-project/clang/test/Sema/typerep-typespec.c
// tags: sema c11
// review: ok
// c-note: upstream checks that `(_Atomic __typeof__(T *) *)0` parses, with
// two "expression result unused" warnings; there are no expected-errors and
// no behaviour. SafeC has no `_Atomic`, no `__typeof__` and no ptr-to-type
// casts, so both casts become plain `0` locals (the typespec itself is
// dropped) and the unused-expression statements become assignments to named
// `var`s so the file is well formed. `dq_items_head` is an `i32` descriptor
// because a ptr parameter does not lower. main is added for the run-mode
// area.
struct dispatch_object_s { x: i32 }

fn _dispatch_queue_get_head(dq_items_head: i32) -> i32 {
    var casted: i32 = 0;
    return casted + dq_items_head * 0;
}

fn g() -> i32 {
    var casted: i32 = 0;
    return casted;
}

fn main() -> i32 {
    return _dispatch_queue_get_head(1) + g();
}
