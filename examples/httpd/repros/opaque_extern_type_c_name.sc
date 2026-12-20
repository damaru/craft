// Repro: `extern "C" { type Foo; }` emits the bare C name `Foo` instead of
// `struct Foo` (spec Q74 says incomplete declaration `struct Foo;`), so C
// rejects the generated file with "unknown type name 'Foo'" (E405) when no
// cinclude header declares the typedef.
extern "C" {
    type Foo;
    fn foo_new() -> ptr Foo;
}
fn main() -> i32 {
    var p: ptr Foo = unsafe { foo_new() };
    return 0;
}
