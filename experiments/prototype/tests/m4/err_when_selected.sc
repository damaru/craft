// err_when_selected.sc: the same type error in the branch that IS taken is reported.

const DEBUG: bool = false;

fn main() -> void {
    when(!DEBUG) {
        const level: i32 = true;
    } else {
        const level: i32 = 1;
    }
}
