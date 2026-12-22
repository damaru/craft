// q: Q122 Q124
// expect: E001 line 10
// §10.4/Q124: a shared reborrow `&m` of `m: mut(i32)` adds a Shared loan on
// `*m`. While `r` is live, writes through `m`, `^m` and moves of `m` conflict;
// the write `*m = 2` below is E001 because `r` is used afterwards.
fn shared_reborrow_write() -> i32 {
    var x: i32 = 1;
    var m: mut(i32) = ^x;
    const r: ref(i32) = &m;
    *m = 2;
    return *r;
}
fn main() -> i32 { return 0; }
