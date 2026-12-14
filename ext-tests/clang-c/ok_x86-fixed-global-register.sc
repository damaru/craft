// source: refs/rust/src/llvm-project/clang/test/Sema/x86-fixed-global-register.c
// tags: sema x86
// review: ok
// c-note: upstream is -fsyntax-only -verify in four configurations
// (x86_64/i386 x reserve/no-reserve): it expects errors for a
// register variable whose size does not match its register (an int
// bound to rsp, a long long to esp, a char to edi) and for reserving
// r11/edi without the matching -target-feature flag. An ok_ file
// must check clean, so the error shapes are made well formed:
// SafeC has no register variables or __asm__ register bindings, so
// `register T name __asm__("reg")` becomes a plain file-scope
// `var name: T = 0;` keeping each variable's name and width
// (long long -> c_longlong, int -> i32, short -> c_short, char ->
// i32 since x as c_char / char-involving casts emit an undefined
// helper, so the char variables use i32). The four #if dimensions
// (X64_NORESERVE/X64_RESERVE/X86_NORESERVE/X86_RESERVE) fold into
// one representative file keeping every distinct variable, and the
// size-mismatch / unsuitable-register expected-errors are dropped.
// main is added for run mode (the C test has none) and returns 0.
var x64_rsp_ok: c_longlong = 0;
var x64_rsp_bad_size: i32 = 0;
var x64_rbp_ok: c_longlong = 0;
var x64_r11_noreserve: c_longlong = 0;
var x64_r11_ok: c_longlong = 0;
var x64_r11d_ok: i32 = 0;
var x64_r11w_ok: c_short = 0;
var x64_r11b_ok: i32 = 0;
var x86_esp_ok: i32 = 0;
var x86_esp_bad_size: c_longlong = 0;
var x86_ebp_ok: i32 = 0;
var x86_edi_noreserve: i32 = 0;
var x86_edi_ok: i32 = 0;
var x86_edi_bad_size: i32 = 0;
fn main() -> i32 { return 0; }
