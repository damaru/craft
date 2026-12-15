// inc/main.sc: include by a relative path and by a computed path (E2g).

comptime fn helper_name() -> str {
    return "lib/extra.sc";
}

include("lib/helper.sc");
include(helper_name());

unsafe fn print_i32(x: i32) -> void;

fn main() -> void {
    unsafe { print_i32(helper()); }
    unsafe { print_i32(extra()); }
}
