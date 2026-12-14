// source: refs/rust/src/llvm-project/clang/test/Sema/ptrauth-struct-function-ptr-field.c
// tags: sema
// review: ok
// c-note: upstream -verify (C and C++ runs): struct Foo { void (*f)(int) __ptrauth(1,1,1); } errors expected ';' at end of declaration list. SafeC has no __ptrauth qualifier and no function-pointer struct fields that lower (ptr/deref do not lower), so the field becomes a well-formed i32 fn-descriptor field f keeping the name, and the qualifier placement error collapses to the well-formed declaration. Added main (C has none) constructing a Foo and checking f==0.
struct Foo { f: i32 }
fn main() -> i32 {
    var foo: Foo = Foo { f: 0 };
    if (foo.f == 0) { return 0; }
    return 1;
}
