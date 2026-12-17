// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-21.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: dominated by va_list pointer-array manipulation: va_start
// skip: through malloc'd va_list slots, vprintf forwarding of the
// skip: va_list, and va_end(**ap_ptr++) whose side effect on ap_ptr
// skip: must be honoured; SafeC has no va_list/vprintf forwarding.
