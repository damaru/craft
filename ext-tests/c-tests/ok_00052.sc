// source: refs/c-testsuite/tests/single-exec/00052.c
// tags: portable c89
// review: ok
// c-note: the struct T declared inside main is hoisted to item level, since
// SafeC has no block-scoped types
struct T { x: i32 }
fn main() -> i32 {
    {
        var s: T = T { x: 0 };
        s.x = 0;
        return s.x;
    }
}
