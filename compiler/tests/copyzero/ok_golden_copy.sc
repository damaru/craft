// dump: hir
// q: Q52 Q77 Q108 Q164
// Copy types are primitives, a struct of Copy parts, a tuple and an array of
// Copy elements, and gc(T) and ref; each read records `copy`.
struct C { n: i32, b: bool }

fn reads(a: i32, s: C, t: (i32, bool), arr: [2]i32, p: gc(i32), r: ref(i32)) -> i32 {
    const x = a;
    const y = s;
    const u = t;
    const v = arr;
    const w = p;
    const z = r;
    return x;
}
