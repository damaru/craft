// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37285.c
// tags: portable c89
extern "C" {
    fn _bfd_abort(s: ptr const c_char) -> void;
}
fn _bfd_xcoff_canonicalize_dynamic_reloc(l_symndx: c_ulonglong) -> void {
    if (l_symndx < (3 as c_ulonglong)) {
        match (l_symndx) {
            0 | 1 => {}
            2 => { _bfd_abort("HI"); }
            default => {}
        }
    }
}
