// dump: hir
// q: Q77 Q108 Q164
// Non-Copy types are own(T), a struct holding one, a tuple and an array with
// an own element, and the exclusive view mut(T); each read records `move`.
struct N { p: own(i32) }

fn reads(a: own(i32), s: N, t: (own(i32), i32), arr: [2]own(i32), m: mut(i32)) -> i32 {
    const x = a;
    const y = s;
    const u = t;
    const v = arr;
    const w = m;
    return 0;
}
