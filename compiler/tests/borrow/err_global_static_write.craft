// q: Q53 Q143
// expect: E003 line 10
// expect: E003 line 14
// §10.9: writing to static data (a top-level `const`, which is stored in
// static storage) outside `unsafe` is E003, and so is forming an exclusive
// borrow `^G[0]` of it.
const G: [2]i32 = [1, 2];

fn write_static() -> void {
    G[0] = 3;
}

fn excl_static() -> void {
    const m: mut(i32) = ^G[0];
}

fn main() -> i32 { return 0; }
