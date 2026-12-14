// source: refs/rust/src/llvm-project/clang/test/Sema/annotate-type.c
// tags: sema attributes
// review: ok
// c-note: upstream checks `clang::annotate_type` placed on types (valid on
// pointer/reference types) and the many illegal placements. SafeC has no type
// attributes, so every annotation is dropped. The valid declarations are kept:
// a `ptr f32` parameter, integer/pointer locals (pointer locals are modelled as
// i32 where the pointer is not the point), an annotated anonymous struct given a
// field, a ten-element array, and a typedef of int written as a fresh alias. All
// error-case declarations (annotations on declarations, with expressions or
// missing arguments) are dropped. main is added for the run-mode area.
struct Anon { x: i32 }

type my_typedef = i32;

fn foo(a: ptr f32) -> void {
    var x1: i32 = 0;
    var x2: i32 = 0;
    var x3: i32 = 0;
    var x4: i32 = 1 + 2;
    var x5: Anon = Anon { x: 0 };
    var array: [10]i32 = [0, ..];
    var t: my_typedef = 0;
    x1 += x2 + x3 + x4 + x5.x + array[0] + t;
}

fn main() -> i32 {
    return 0;
}
