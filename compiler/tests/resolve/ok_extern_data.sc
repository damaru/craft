// extern "C" data declarations (var and const, scalar and array).
extern "C" {
    var ext_x: i32;
    var ext_arr: [4]i32;
    const ext_c: i32;
}

fn main() -> i32 {
    unsafe {
        ext_x = 1;
        return ext_x + ext_arr[0] + ext_c;
    }
}
