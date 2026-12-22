// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sar.c
// tags: portable c89
// c-note: the struct tag foo is renamed foo_s (a tag and the foo
// c-note: array would collide in one namespace); char literals are
// c-note: cast to c_char.
struct foo_s { a: c_char }
var foo: [100]foo_s = [foo_s { a: 0 as c_char }, ..];
fn main() -> i32 {
    unsafe {
        foo[1 as usize].a = '1' as c_char;
        foo[2 as usize].a = '2' as c_char;
    }
    return 0;
}
