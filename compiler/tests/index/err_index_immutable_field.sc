// q: Q77
// A field of a const array's element is not writable: an index place is a
// place only when its base is, so the mutability predicate recurses.
// expect: E003 line 9 col 9
struct P { x: i32 }

fn f() -> void {
    const c: [2]P = [P { x: 0 }, P { x: 1 }];
    c[0].x = 5;
}
