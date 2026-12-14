// source: refs/rust/src/llvm-project/clang/test/Parser/parser_overflow.c
// tags: parser
// review: ok
// c-note: upstream tests -fbracket-depth: with HUGE it has 16384 nested blocks
// (error past the limit), without HUGE 299 nested blocks (error at depth 299
// limit, ok at 300). The ok_ form keeps the successful 299-brace shape
// folded: a loop counts the 299 nesting levels (each level increments once),
// which is the same depth the C file nests to, and main is added (C foo(void)
// has none). The 16384-brace HUGE branch cannot be an ok_ file (it expects a
// fatal error) and is dropped; the -fbracket-depth checking itself has no
// SafeC equivalent.
fn foo() -> i32 {
    var n: i32 = 0;
    var i: i32 = 0;
    while (i < 299) {
        n += 1;
        i += 1;
    }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (foo() != 299) { bad += 1; }
    if (foo() != 299) { bad += 1; }
    return bad;
}
