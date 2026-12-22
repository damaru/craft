// expect: E505 line 11
// q: Q99
// M4b B25 / ISS-675 #5: the inferred `Add(T)` constraint of a generalised
// function is checked at the call; a type with no addition is E505.
struct W { a: i32 }

fn double(x) { return x + x; }

fn main() -> i32 {
    const w = W { a: 1 };
    const y = double(w);
    return 0;
}
