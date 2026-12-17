// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr51581-2.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __attribute__((noinline, noclone)) annotations are dropped.
// c-note: the empty asm("") in the init loop is a barrier and is dropped.
// c-note: globals a/b/c/d are renamed ga_arr/gb_arr/gc_arr/gd_arr and
// c-note: every access is inside unsafe. The #if on int/long long sizes
// c-note: resolves to the taken branch (4 and 8). Constants above the
// c-note: i32 literal range (0xaaaaaaab, 0xaf286bcb) are composed from
// c-note: 16-bit chunks as c_ulonglong (43690*65536+43691 and
// c-note: 44840*65536+27563); ~0 is written (0 as c_uint) - 1.
// c-note: __INT_MAX__ assignments use the signed literal spellings.
var ga_arr: [4096]i32 = [0, ..];
var gb_arr: [4096]c_uint = [0 as c_uint, ..];
var gc_arr: [4096]i32 = [0, ..];
var gd_arr: [4096]c_uint = [0 as c_uint, ..];
extern "C" {
    fn abort() -> void;
}
fn f1() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            gc_arr[i as usize] = ga_arr[i as usize] % 3;
        }
    }
}
fn f2() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            gd_arr[i as usize] = gb_arr[i as usize] % (3 as c_uint);
        }
    }
}
fn f3() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            gc_arr[i as usize] = ga_arr[i as usize] % 18;
        }
    }
}
fn f4() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            gd_arr[i as usize] = gb_arr[i as usize] % (18 as c_uint);
        }
    }
}
fn f5() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            gc_arr[i as usize] = ga_arr[i as usize] % 19;
        }
    }
}
fn f6() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            gd_arr[i as usize] = gb_arr[i as usize] % (19 as c_uint);
        }
    }
}
fn f7() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            var x: i32 = ((((ga_arr[i as usize] as c_longlong * (0x55555556 as c_longlong)) as c_ulonglong) >> (32 as c_ulonglong)) as i32) - (ga_arr[i as usize] >> 31);
            gc_arr[i as usize] = ga_arr[i as usize] - x * 3;
        }
    }
}
fn f8() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            var m: c_ulonglong = (43690 as c_ulonglong * 65536 as c_ulonglong) + (43691 as c_ulonglong);
            var x: c_uint = (((gb_arr[i as usize] as c_ulonglong * m) >> (32 as c_ulonglong)) as c_uint) >> (1 as c_uint);
            gd_arr[i as usize] = gb_arr[i as usize] - x * (3 as c_uint);
        }
    }
}
fn f9() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            var x: i32 = (((((ga_arr[i as usize] as c_longlong * (0x38e38e39 as c_longlong)) as c_ulonglong) >> (32 as c_ulonglong)) as i32) >> 2) - (ga_arr[i as usize] >> 31);
            gc_arr[i as usize] = ga_arr[i as usize] - x * 18;
        }
    }
}
fn f10() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            var x: c_uint = (((gb_arr[i as usize] as c_ulonglong * (0x38e38e39 as c_ulonglong)) >> (32 as c_ulonglong)) as c_uint) >> (2 as c_uint);
            gd_arr[i as usize] = gb_arr[i as usize] - x * (18 as c_uint);
        }
    }
}
fn f11() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            var x: i32 = (((((ga_arr[i as usize] as c_longlong * (0x6bca1af3 as c_longlong)) as c_ulonglong) >> (32 as c_ulonglong)) as i32) >> 3) - (ga_arr[i as usize] >> 31);
            gc_arr[i as usize] = ga_arr[i as usize] - x * 19;
        }
    }
}
fn f12() -> void {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            var m: c_ulonglong = (44840 as c_ulonglong * 65536 as c_ulonglong) + (27563 as c_ulonglong);
            var tmp: c_uint = ((gb_arr[i as usize] as c_ulonglong * m) >> (32 as c_ulonglong)) as c_uint;
            var x: c_uint = (((gb_arr[i as usize] - tmp) >> (1 as c_uint)) + tmp) >> (4 as c_uint);
            gd_arr[i as usize] = gb_arr[i as usize] - x * (19 as c_uint);
        }
    }
}
fn main() -> i32 {
    unsafe {
        for (var i: i32 = 0; i < 4096; i += 1) {
            ga_arr[i as usize] = i - 2048;
            gb_arr[i as usize] = i as c_uint;
        }
        ga_arr[0] = -2147483647 - 1;
        ga_arr[1] = -2147483647;
        ga_arr[4095] = 2147483647;
        gb_arr[4095] = (0 as c_uint) - (1 as c_uint);
    }
    f1();
    f2();
    unsafe {
        for (var i2: i32 = 0; i2 < 4096; i2 += 1) {
            if (gc_arr[i2 as usize] != ga_arr[i2 as usize] % 3 || gd_arr[i2 as usize] != gb_arr[i2 as usize] % (3 as c_uint)) {
                abort();
            }
        }
    }
    f3();
    f4();
    unsafe {
        for (var i3: i32 = 0; i3 < 4096; i3 += 1) {
            if (gc_arr[i3 as usize] != ga_arr[i3 as usize] % 18 || gd_arr[i3 as usize] != gb_arr[i3 as usize] % (18 as c_uint)) {
                abort();
            }
        }
    }
    f5();
    f6();
    unsafe {
        for (var i4: i32 = 0; i4 < 4096; i4 += 1) {
            if (gc_arr[i4 as usize] != ga_arr[i4 as usize] % 19 || gd_arr[i4 as usize] != gb_arr[i4 as usize] % (19 as c_uint)) {
                abort();
            }
        }
    }
    f7();
    f8();
    unsafe {
        for (var i5: i32 = 0; i5 < 4096; i5 += 1) {
            if (gc_arr[i5 as usize] != ga_arr[i5 as usize] % 3 || gd_arr[i5 as usize] != gb_arr[i5 as usize] % (3 as c_uint)) {
                abort();
            }
        }
    }
    f9();
    f10();
    unsafe {
        for (var i6: i32 = 0; i6 < 4096; i6 += 1) {
            if (gc_arr[i6 as usize] != ga_arr[i6 as usize] % 18 || gd_arr[i6 as usize] != gb_arr[i6 as usize] % (18 as c_uint)) {
                abort();
            }
        }
    }
    f11();
    f12();
    unsafe {
        for (var i7: i32 = 0; i7 < 4096; i7 += 1) {
            if (gc_arr[i7 as usize] != ga_arr[i7 as usize] % 19 || gd_arr[i7 as usize] != gb_arr[i7 as usize] % (19 as c_uint)) {
                abort();
            }
        }
    }
    return 0;
}
