// inc/cyc/a.sc: a cycle a -> b -> a is an error (E2g).
include("b.sc");

fn a() -> i32 {
    return 1;
}
