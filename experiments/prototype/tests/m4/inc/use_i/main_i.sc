// inc/use_i/main_i.sc: "extra.sc" is not next to this file; it is found through -I.
include("extra.sc");

unsafe fn print_i32(x: i32) -> void;

fn main() -> void {
    unsafe { print_i32(extra()); }
}
