// M9c: closure-capture thunk generation for `start` (plain fn and closure).
// mode: run
// exit: 0
// q: Q62 Q132 Q144 Q150 Q182 Q197

fn worker() -> i32 {
    return 7;
}

fn main() -> i32 {
    const x: i32 = 10;
    const r: i32 = scope {
        const f: () -> i32 = worker;
        const t1 = start f;
        const c: ref(() -> i32) = () -> i32 => x + 5;
        const t2 = start c;
        const _ = t1;
        const _ = t2;
        42
    };
    if (r != 42) { return 1; }
    0
}
