// expect: E506 line 16
// q: Q97
// Two satisfactions of one requirement for the same argument tuple are an
// error: at most one satisfaction may exist for a requirement and a tuple.
requirement Show(T: type) {
    fn show(x: ref(T)) -> i32;
}

struct A { x: i32 }

fn a_show(x: ref(A)) -> i32 {
    return x.x;
}

satisfy Show(A) { const show = a_show; }
satisfy Show(A) { const show = a_show; }
