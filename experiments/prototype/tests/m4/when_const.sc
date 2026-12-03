// when_const.sc: `when` on a compile-time constant (E2b). The branch that is not taken
// holds a type error; it is parsed but not checked, so the program still compiles.

unsafe fn print_i32(x: i32) -> void;

const DEBUG: bool = false;

when(DEBUG) {
    fn mode() -> i32 { return true; }
} else {
    fn mode() -> i32 { return 1; }
}

fn main() -> void {
    when(DEBUG) {
        const level: i32 = true;
        unsafe { print_i32(level); }
    } else {
        const level: i32 = 1;
        unsafe { print_i32(level); }
    }
    unsafe { print_i32(mode()); }
}
