// foreach_hand.sc: the hand-written loop that foreach.sc must match (E2a).

unsafe fn print_i32(x: i32) -> void;

fn main() -> void {
    const list: [3]i32 = [3]i32{1, 2, 3};
    for i in 0..3 {
        unsafe { print_i32(list[i]); }
    }
}
