// source: refs/rust/src/llvm-project/clang/test/Sema/excess-embed-data.c
// tags: sema c23
// review: ok
// c-note: expected-warning (C) / expected-error (C++) upstream for excess
// elements when #embed data overflows an array or struct initializer.
// SafeC has no #embed, so the embedded byte count is modelled as the
// integer 1 (one excess element) and each case becomes a count check:
// truncated to capacity, excess = total - capacity when positive. The C
// test's dimensions are kept in the c-note: a[8]=6x+embed, b[8]=embed,
// c[3000]=6x+embed, d[3 char]=embed, e[3000 char]=1+embed, S{arr[3]} and
// S1{S} each embed then x. Arrays/structs-of-arrays do not lower
// (E600-slice), so cases() counts with i32s only. main added for run
// mode; the C test has none.
struct S { arr0: i32, arr1: i32, arr2: i32 }

struct S1 { s_arr0: i32 }

fn excess(total: i32, cap: i32) -> i32 {
    if (total > cap) { return total - cap; }
    return 0;
}

fn cases(x: i32) -> i32 {
    var bad: i32 = 0;
    var embed: i32 = 1;
    if (excess(6 + embed, 8) != 0) { bad += 1; }
    if (excess(embed, 8) != 0) { bad += 1; }
    if (excess(6 + embed, 3000) != 0) { bad += 1; }
    if (excess(embed, 3) != 0) { bad += 1; }
    if (excess(1 + embed, 3000) != 0) { bad += 1; }
    var s: S = S { arr0: 0, arr1: 0, arr2: 0 };
    if (excess(embed + 1, 3) != 0) { bad += 1; }
    var s1: S1 = S1 { s_arr0: 0 };
    if (excess(embed + 1, 3) != 0) { bad += 1; }
    if (excess(9, 8) != 1) { bad += 1; }
    return bad + s.arr0 + s1.s_arr0;
}

fn main() -> i32 {
    return cases(1);
}
