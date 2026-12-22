// q: Q122
// expect: E003 line 8
// Q122/§10.4: `&p` on a `ref(a, T)` is `p` (a copy), but `^p` on a shared
// borrow is E003 ("cannot exclusively borrow ... through a shared borrow").
fn excl_of_ref() -> i32 {
    var x: i32 = 1;
    const p: ref(i32) = &x;
    var m: mut(i32) = ^p;
    *m = 2;
    return *m;
}
fn main() -> i32 { return 0; }
