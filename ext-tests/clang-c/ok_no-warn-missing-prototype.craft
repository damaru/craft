// source: refs/rust/src/llvm-project/clang/test/Sema/no-warn-missing-prototype.c
// tags: sema msvc
// review: ok
// c-note: expected-no-diagnostics upstream: the entry-point names (main,
// efi_main, wmain, wWinMain, WinMain, DllMain) are exempt from
// -Wmissing-prototypes. The MS block is kept (the -DMS runs): wchar_t is a
// 32-bit code unit (u32), bool is a bool return, and `unsigned` is c_uint.
fn main() -> i32 {
    return 0;
}

fn efi_main() -> i32 {
    return 0;
}

fn wmain(argc: i32, a: ptr ptr u32, b: ptr ptr u32) -> i32 {
    return 0;
}

fn wWinMain(a: ptr void, b: ptr void, c: ptr u32, d: i32) -> i32 {
    return 0;
}

fn WinMain(a: ptr void, b: ptr void, c: ptr u8, d: i32) -> i32 {
    return 0;
}

fn DllMain(a: ptr void, b: c_uint, c: ptr void) -> bool {
    return true;
}
