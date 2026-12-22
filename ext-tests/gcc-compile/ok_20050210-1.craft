// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050210-1.c
// tags: portable c89 needs-cpp
// c-note: __SIZE_TYPE__ size_t becomes usize.
union U { c: i32 }
var foo: U = U { c: 0 };
fn bar() -> i32 {
    var addr: usize = 0;
    unsafe {
        addr = ((&foo) as ptr U) as usize;
    }
    var r: bool = !(((addr & (3 as usize)) == 0) && ((addr & (1 as usize)) == 0));
    return r as i32;
}
