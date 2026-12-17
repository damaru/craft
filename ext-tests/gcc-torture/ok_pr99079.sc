// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr99079.c
// tags: portable c89 needs-libc gcc-ext
// skip: UB: relies on signed overflow of (1 << 31) in foo when converted to unsigned long long (4897637220ULL % s is the dividend itself only under the overflowed shift); SafeC has no well-defined equivalent for the overflowing signed shift.
