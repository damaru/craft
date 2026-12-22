// expect: E300 line 10 col 29
// q: Q84
// The written list says `s` is captured by a shared borrow, but the body
// moves it, so the list and the use disagree (capture.c check_list).  The
// captured value must be non-Copy for the read to be a move.
struct S { o: own(i32) }

fn main() -> i32 {
    const s: S = S { o: box(1) };
    const f = (x: i32) use [&s] -> i32 => { const t = s; x };
    return f(0);
}
