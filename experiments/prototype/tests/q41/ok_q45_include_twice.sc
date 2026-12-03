// Q45 (R6-07): a second include of the same resolved file is a no-op
include("sub/lib.sc");
include("sub/lib.sc");

fn main() -> void {
    const n: i32 = helper();
}
