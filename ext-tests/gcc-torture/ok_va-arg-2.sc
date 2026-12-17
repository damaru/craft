// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: va_list/va_start/va_arg have no SafeC equivalent, so each
// c-note: fN keeps its N leading dummy int parameters and format
// c-note: pointer, and takes the sixteen trailing ints (0 .. 15,
// c-note: the same at every call in main) as explicit i32 params
// c-note: packed into a local array the loop reads through a ptr,
// c-note: in va_arg order. *format++ is sequenced (read char, then
// c-note: advance both pointers). strlen is an extern declaration.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
const hexarr: [17]c_char = ['0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, 'a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char];
const fmtarr: [17]c_char = ['0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, 'a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char];
fn to_hex(a: c_uint) -> i32 {
    if (a > (15 as c_uint)) {
        abort();
    }
    return hexarr[a as usize] as i32;
}
fn f0(format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (16 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f1(a1: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (15 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f2(a1: i32, a2: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (14 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f3(a1: i32, a2: i32, a3: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (13 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f4(a1: i32, a2: i32, a3: i32, a4: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (12 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f5(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (11 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f6(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (10 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f7(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (9 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f8(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (8 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f9(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, a9: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (7 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f10(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, a9: i32, a10: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (6 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f11(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, a9: i32, a10: i32, a11: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (5 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f12(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, a9: i32, a10: i32, a11: i32, a12: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (4 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f13(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, a9: i32, a10: i32, a11: i32, a12: i32, a13: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (3 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f14(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, a9: i32, a10: i32, a11: i32, a12: i32, a13: i32, a14: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (2 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn f15(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, a8: i32, a9: i32, a10: i32, a11: i32, a12: i32, a13: i32, a14: i32, a15: i32, format: ptr c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32, v6: i32, v7: i32, v8: i32, v9: i32, v10: i32, v11: i32, v12: i32, v13: i32, v14: i32, v15: i32) -> void {
    var arr: [16]i32 = [v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15];
    var fp: ptr c_char = format;
    var ap: ptr i32 = (&arr[0]) as ptr i32;
    unsafe {
        if (strlen(format) != (1 as usize)) {
            abort();
        }
        while (*fp != (0 as c_char)) {
            var fc: c_char = *fp;
            fp = fp + 1;
            if (fc != (to_hex((*ap) as c_uint) as c_char)) {
                abort();
            }
            ap = ap + 1;
        }
    }
    return;
}
fn main() -> i32 {
    unsafe {
        f0((&fmtarr[0]) as ptr c_char, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f1(0, ((&fmtarr[0]) as ptr c_char) + 1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f2(0, 1, ((&fmtarr[0]) as ptr c_char) + 2, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f3(0, 1, 2, ((&fmtarr[0]) as ptr c_char) + 3, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f4(0, 1, 2, 3, ((&fmtarr[0]) as ptr c_char) + 4, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f5(0, 1, 2, 3, 4, ((&fmtarr[0]) as ptr c_char) + 5, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f6(0, 1, 2, 3, 4, 5, ((&fmtarr[0]) as ptr c_char) + 6, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f7(0, 1, 2, 3, 4, 5, 6, ((&fmtarr[0]) as ptr c_char) + 7, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f8(0, 1, 2, 3, 4, 5, 6, 7, ((&fmtarr[0]) as ptr c_char) + 8, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f9(0, 1, 2, 3, 4, 5, 6, 7, 8, ((&fmtarr[0]) as ptr c_char) + 9, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f10(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, ((&fmtarr[0]) as ptr c_char) + 10, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f11(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ((&fmtarr[0]) as ptr c_char) + 11, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f12(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, ((&fmtarr[0]) as ptr c_char) + 12, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f13(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, ((&fmtarr[0]) as ptr c_char) + 13, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f14(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, ((&fmtarr[0]) as ptr c_char) + 14, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
        f15(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, ((&fmtarr[0]) as ptr c_char) + 15, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    }
    exit(0);
    return 0;
}
