// mode: run
// q: Q53 Q143
// Spec §6.4: a top-level `const` is readable and borrowable in safe code; `&G`
// has the static lifetime.  Static globals are never dropped.
const LIMIT: i32 = 7;

fn read() -> i32 {
    return LIMIT;
}

fn borrow() -> i32 {
    const r: ref(i32) = &LIMIT;
    return *r;
}

fn main() -> i32 {
    return read() - LIMIT;
}
