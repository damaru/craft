// Without pragma(dynamic); `list` and `map` are ordinary identifiers (grammar.md 3 note 12).
struct map { k: i32 }

fn demo(list: i32, n: i32) -> i32 {
    const a = list;
    const b = list + 1;
    const c = map { k: 1 };
    const d = map;
    if map == d { return 1; }
    return 0;
}
