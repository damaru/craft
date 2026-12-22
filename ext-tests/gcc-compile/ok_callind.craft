// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/callind.c
// tags: portable c89
// c-note: K&R definition normalised; int (**foo)() becomes
// c-note: ptr ptr ((i32) -> i32), concretising the unspecified
// c-note: function parameters to the one argument passed. (foo)[1] =
// c-note: bar is spelled foo[1] = (&bar) as ptr ((i32) -> i32) and
// c-note: foo[a] is dereferenced into a temporary before the call.
// c-note: bar falls off the end in C; return 0 added. The dg lines
// c-note: are dropped.
fn bar(foo: ptr ptr ((i32) -> i32), a: i32) -> i32 {
    var f: (i32) -> i32 = null;
    unsafe {
        foo[1 as usize] = (&bar) as ptr ((i32) -> i32);
        f = *foo[a as usize];
    }
    f(1);
    return 0;
}
