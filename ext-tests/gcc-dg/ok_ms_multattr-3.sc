// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_multattr-3.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; format_arg(1)/format_arg(2)
// c-note: on ngettext have no SafeC equivalent and are dropped.
// c-note: printf via cinclude stdio.h; literals bound in named consts
// c-note: and passed as ptr const c_char via raw_ptr(...) as ... .
// c-note: Ternary in second ngettext arg becomes if-expression.
// c-note: dg-warning expectations have no SafeC counterpart.
use io = cinclude("stdio.h");

extern "C" {
    fn ngettext(msgid1: ptr const c_char, msgid2: ptr const c_char, n: c_ulong) -> ptr const c_char;
}

const FMT_A: str = "%d foo";
const FMT_B: str = "%d foos";
const FMT_BLD: str = "%ld foos";
const FMT_LD_A: str = "%ld foo";
const MSG_1: str = "1 foo";
const MSG_MANY: str = "many foos";
const MSG_EMPTY: str = "";
const MSG_NO: str = "no foos";

fn foo(l: c_long, nfoo: i32) -> void {
    io.printf(ngettext(raw_ptr(FMT_A) as ptr const c_char, raw_ptr(FMT_B) as ptr const c_char, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(FMT_A) as ptr const c_char, raw_ptr(FMT_B) as ptr const c_char, l as c_ulong), l);
    io.printf(ngettext(raw_ptr(FMT_A) as ptr const c_char, raw_ptr(FMT_BLD) as ptr const c_char, l as c_ulong), l);
    io.printf(ngettext(raw_ptr(FMT_LD_A) as ptr const c_char, raw_ptr(FMT_B) as ptr const c_char, l as c_ulong), l);
    io.printf(ngettext(raw_ptr(MSG_1) as ptr const c_char, raw_ptr(FMT_B) as ptr const c_char, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(MSG_1) as ptr const c_char, raw_ptr(MSG_MANY) as ptr const c_char, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(MSG_EMPTY) as ptr const c_char, raw_ptr(FMT_B) as ptr const c_char, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(MSG_1) as ptr const c_char, if (nfoo > 0) { raw_ptr(FMT_B) as ptr const c_char } else { raw_ptr(MSG_NO) as ptr const c_char }, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(FMT_A) as ptr const c_char, if (nfoo > 0) { raw_ptr(FMT_B) as ptr const c_char } else { raw_ptr(MSG_NO) as ptr const c_char }, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(FMT_LD_A) as ptr const c_char, if (nfoo > 0) { raw_ptr(FMT_B) as ptr const c_char } else { raw_ptr(MSG_NO) as ptr const c_char }, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(FMT_A) as ptr const c_char, if (nfoo > 0) { raw_ptr(FMT_BLD) as ptr const c_char } else { raw_ptr(MSG_NO) as ptr const c_char }, nfoo as c_ulong), nfoo);
    io.printf(ngettext(raw_ptr(FMT_A) as ptr const c_char, if (nfoo > 0) { raw_ptr(FMT_B) as ptr const c_char } else { raw_ptr(FMT_BLD) as ptr const c_char }, nfoo as c_ulong), nfoo);
}
