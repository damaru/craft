cinclude(stdlib.h);

extern "C" {
    fn abs(x: c_int) -> c_int;
}

pub extern "C" fn safec_add(a: c_int, b: c_int) -> c_int {
    return a + b;
}

fn main() -> i32 {
    var r: c_int = 0;
    unsafe {
        r = abs(-42 as c_int);
    }
    return safec_add(r, 0) as i32;
}