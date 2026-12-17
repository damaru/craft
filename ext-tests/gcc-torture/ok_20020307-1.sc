// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020307-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the FUNC(N) macro is expanded into ff3..ff31 (f16 and f32 are
// c-note: reserved type names); MASK and BITS are inlined with c_ulong
// c-note: arithmetic after converting j as c_ulong.
use libc = cinclude("stdlib.h");
fn ff3(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 3) - 1)) >= (((1 as c_ulong) << 2) + 2)) {
        libc.abort();
    }
}
fn ff4(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 4) - 1)) >= (((1 as c_ulong) << 3) + 2)) {
        libc.abort();
    }
}
fn ff5(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 5) - 1)) >= (((1 as c_ulong) << 4) + 2)) {
        libc.abort();
    }
}
fn ff6(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 6) - 1)) >= (((1 as c_ulong) << 5) + 2)) {
        libc.abort();
    }
}
fn ff7(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 7) - 1)) >= (((1 as c_ulong) << 6) + 2)) {
        libc.abort();
    }
}
fn ff8(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 8) - 1)) >= (((1 as c_ulong) << 7) + 2)) {
        libc.abort();
    }
}
fn ff9(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 9) - 1)) >= (((1 as c_ulong) << 8) + 2)) {
        libc.abort();
    }
}
fn ff10(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 10) - 1)) >= (((1 as c_ulong) << 9) + 2)) {
        libc.abort();
    }
}
fn ff11(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 11) - 1)) >= (((1 as c_ulong) << 10) + 2)) {
        libc.abort();
    }
}
fn ff12(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 12) - 1)) >= (((1 as c_ulong) << 11) + 2)) {
        libc.abort();
    }
}
fn ff13(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 13) - 1)) >= (((1 as c_ulong) << 12) + 2)) {
        libc.abort();
    }
}
fn ff14(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 14) - 1)) >= (((1 as c_ulong) << 13) + 2)) {
        libc.abort();
    }
}
fn ff15(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 15) - 1)) >= (((1 as c_ulong) << 14) + 2)) {
        libc.abort();
    }
}
fn ff16(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 16) - 1)) >= (((1 as c_ulong) << 15) + 2)) {
        libc.abort();
    }
}
fn ff17(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 17) - 1)) >= (((1 as c_ulong) << 16) + 2)) {
        libc.abort();
    }
}
fn ff18(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 18) - 1)) >= (((1 as c_ulong) << 17) + 2)) {
        libc.abort();
    }
}
fn ff19(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 19) - 1)) >= (((1 as c_ulong) << 18) + 2)) {
        libc.abort();
    }
}
fn ff20(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 20) - 1)) >= (((1 as c_ulong) << 19) + 2)) {
        libc.abort();
    }
}
fn ff21(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 21) - 1)) >= (((1 as c_ulong) << 20) + 2)) {
        libc.abort();
    }
}
fn ff22(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 22) - 1)) >= (((1 as c_ulong) << 21) + 2)) {
        libc.abort();
    }
}
fn ff23(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 23) - 1)) >= (((1 as c_ulong) << 22) + 2)) {
        libc.abort();
    }
}
fn ff24(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 24) - 1)) >= (((1 as c_ulong) << 23) + 2)) {
        libc.abort();
    }
}
fn ff25(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 25) - 1)) >= (((1 as c_ulong) << 24) + 2)) {
        libc.abort();
    }
}
fn ff26(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 26) - 1)) >= (((1 as c_ulong) << 25) + 2)) {
        libc.abort();
    }
}
fn ff27(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 27) - 1)) >= (((1 as c_ulong) << 26) + 2)) {
        libc.abort();
    }
}
fn ff28(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 28) - 1)) >= (((1 as c_ulong) << 27) + 2)) {
        libc.abort();
    }
}
fn ff29(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 29) - 1)) >= (((1 as c_ulong) << 28) + 2)) {
        libc.abort();
    }
}
fn ff30(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 30) - 1)) >= (((1 as c_ulong) << 29) + 2)) {
        libc.abort();
    }
}
fn ff31(j: c_long) -> void {
    if (((j as c_ulong) & (((1 as c_ulong) << 31) - 1)) >= (((1 as c_ulong) << 30) + 2)) {
        libc.abort();
    }
}
fn main() -> i32 {
    ff3(0 as c_long);
    ff4(0 as c_long);
    ff5(0 as c_long);
    ff6(0 as c_long);
    ff7(0 as c_long);
    ff8(0 as c_long);
    ff9(0 as c_long);
    ff10(0 as c_long);
    ff11(0 as c_long);
    ff12(0 as c_long);
    ff13(0 as c_long);
    ff14(0 as c_long);
    ff15(0 as c_long);
    ff16(0 as c_long);
    ff17(0 as c_long);
    ff18(0 as c_long);
    ff19(0 as c_long);
    ff20(0 as c_long);
    ff21(0 as c_long);
    ff22(0 as c_long);
    ff23(0 as c_long);
    ff24(0 as c_long);
    ff25(0 as c_long);
    ff26(0 as c_long);
    ff27(0 as c_long);
    ff28(0 as c_long);
    ff29(0 as c_long);
    ff30(0 as c_long);
    ff31(0 as c_long);
    libc.exit(0);
    return 0;
}
