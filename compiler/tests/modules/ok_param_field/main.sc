// ISS-146: an imported struct used only as a parameter annotation must still
// resolve a field read, including a field whose type is another imported
// struct.  Before the fix the field type was never elaborated, `check_field`
// returned nothing, and the read was reported as
// "E399: expression kind 10 is not implemented yet".
use d = include("dep.sc");

fn total(a: d.R, b: d.R) -> i32 {
    return a.n + a.inner.m + b.n + b.inner.m;
}

fn main() -> i32 {
    return 0;
}
