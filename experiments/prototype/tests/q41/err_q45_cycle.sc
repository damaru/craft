// expect: include cycle
// Q45: a cycle of includes stays an error
include("sub/cyc_a.sc");

fn main() -> void {
}
