// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr88347.c
// tags: portable c89 needs-cpp
// c-note: the #include of ../../gcc.target/powerpc/ppc-switch-2.c is
// c-note: inlined by hand (test_switch); its dg options and target
// c-note: restrictions are dropped. Parameters a, b, c are renamed
// c-note: av, bv, cv.
extern "C" {
    fn call(x: c_long) -> c_long;
}
fn test_switch(av: c_long, bv: c_long) -> c_long {
    var cv: c_long = 0 as c_long;
    match av {
        0 => {
            cv = 0 as c_long - bv;
        }
        1 => {
            cv = ~bv;
        }
        2 => {
            cv = bv + (1 as c_long);
        }
        3 => {
            cv = bv - (2 as c_long);
        }
        4 => {
            cv = bv * (3 as c_long);
        }
        5 => {
            cv = bv / (4 as c_long);
        }
        6 => {
            cv = bv << (5 as c_long);
        }
        7 => {
            cv = bv >> (6 as c_long);
        }
        8 => {
            cv = bv | (7 as c_long);
        }
        9 => {
            cv = bv ^ (8 as c_long);
        }
        default => {
            cv = bv & (9 as c_long);
        }
    }
    return call(cv) + (1 as c_long);
}
