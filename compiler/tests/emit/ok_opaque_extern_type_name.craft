// q: Q74
// A hand-written `extern "C" { type NAME; }` is emitted as `struct NAME;`
// and spelled `struct NAME` in C, matching Q74.
extern "C" {
    type Foo;
    fn foo_new() -> ptr Foo;
    fn foo_free(p: ptr Foo) -> void;
}
fn keep(p: ptr Foo) -> ptr Foo { return p; }
fn main() -> i32 {
    var p: ptr Foo = null;
    p = keep(p);
    return 0;
}
