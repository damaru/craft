// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83510.c
// tags: portable c89
extern "C" {
    fn get_flag() -> i32;
    fn wfm(ctx: ptr xyz, n: i32, v: c_uint) -> void;
}
struct xyz {
    a0: c_uint
}
var arr: [10]c_uint = [0, ..];
fn f(ctx: ptr xyz, number: c_uint) -> c_uint {
    var r: c_uint = 0 as c_uint;
    match number {
        9 => {
            unsafe {
                r = (*ctx).a0;
            }
        }
        10..=19 => {
            unsafe {
                r = arr[(number - (10 as c_uint)) as usize];
            }
        }
        default => {
            r = 0 as c_uint;
        }
    }
    return r;
}
fn g(ctx: ptr xyz) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        wfm(ctx, i, f(ctx, i as c_uint));
    }
    return 0;
}
fn g_signed(ctx: ptr xyz) -> i32 {
    for (var i: i32 = 0; i < 10; i += 1) {
        wfm(ctx, i, f(ctx, i as c_uint));
    }
    return 0;
}
fn test_2(ctx: ptr xyz) -> void {
    for (var i: i32 = 0; i < 10; i += 1) {
        if (get_flag() != 0) {
            wfm(ctx, i, f(ctx, i as c_uint));
        }
    }
}
fn test_3(ctx: ptr xyz) -> void {
    for (var i: c_uint = 0 as c_uint; i < (10 as c_uint); i += (1 as c_uint)) {
        match i {
            9 => {
                unsafe {
                    wfm(ctx, i as i32, (*ctx).a0);
                }
            }
            10..=19 => {
                if (get_flag() != 0) {
                    unsafe {
                        wfm(ctx, i as i32, arr[(i - (10 as c_uint)) as usize]);
                    }
                }
            }
            default => {
            }
        }
    }
}
fn test_3_signed(ctx: ptr xyz) -> void {
    for (var i: i32 = 0; i < 10; i += 1) {
        match i {
            9 => {
                unsafe {
                    wfm(ctx, i, (*ctx).a0);
                }
            }
            10..=19 => {
                if (get_flag() != 0) {
                    unsafe {
                        wfm(ctx, i, arr[i as usize]);
                    }
                }
            }
            default => {
            }
        }
    }
}
fn test_4(ctx: ptr xyz) -> void {
    var j: c_uint = 0 as c_uint;
    for (var i: c_uint = 0 as c_uint; i < (10 as c_uint); i += (1 as c_uint)) {
        match i {
            9 => {
                unsafe {
                    wfm(ctx, i as i32, (*ctx).a0);
                }
            }
            10..=19 => {
                for (j = 0 as c_uint; j < (5 as c_uint); j += (1 as c_uint)) {
                    unsafe {
                        wfm(ctx, i as i32, arr[(i - (10 as c_uint)) as usize]);
                    }
                }
            }
            default => {
            }
        }
    }
}
fn test_4_signed(ctx: ptr xyz) -> void {
    var j: i32 = 0;
    for (var i: i32 = 0; i < 10; i += 1) {
        match i {
            9 => {
                unsafe {
                    wfm(ctx, i, (*ctx).a0);
                }
            }
            10..=19 => {
                for (j = 0; j < 5; j += 1) {
                    unsafe {
                        wfm(ctx, i, arr[i as usize]);
                    }
                }
            }
            default => {
            }
        }
    }
}
fn test_5(ctx: ptr xyz) -> void {
    for (var i: c_uint = 10 as c_uint; i < (20 as c_uint); i += (1 as c_uint)) {
        unsafe {
            wfm(ctx, i as i32, arr[(i - (10 as c_uint)) as usize]);
        }
    }
}
fn test_5_signed(ctx: ptr xyz) -> void {
    for (var i: i32 = 10; i < 20; i += 1) {
        unsafe {
            wfm(ctx, i, arr[(i - 10) as usize]);
        }
    }
}
