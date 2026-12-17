// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010605-1.c
// tags: portable c89
// c-note: the nested inline function fff is lifted to file scope; main's
// c-note: return of the bool comparison becomes an if returning 1 else 0.
fn fff(x: i32) -> i32 {
    return x * 10;
}

fn main() -> i32 {
    var v: i32 = 42;
    if fff(v) != 420 {
        return 1;
    }
    return 0;
}
