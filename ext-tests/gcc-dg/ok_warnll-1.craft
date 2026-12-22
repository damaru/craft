// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/warnll-1.c
// tags: portable needs-libc c99
// c-note: -Wformat warning probes dropped; format.h include resolved by hand, printf via cinclude stdio and scanf hand extern (not in cinclude stdio, E200 otherwise); long long -> c_longlong, unsigned long long -> c_ulonglong
use io = cinclude("stdio.h");

extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}

fn foo(ll: c_longlong, ull: c_ulonglong, lln: ptr c_longlong, llp: ptr c_longlong, ullp: ptr c_ulonglong) -> void {
    io.printf("%lld%lli%llo%llu%llx%llX%lln", ll, ll, ull, ull, ull, ull, lln);
    scanf("%lld%lli%llo%llu%llx%llX%lln", llp, llp, ullp, ullp, ullp, ullp, lln);
    io.printf("%qd", ll);
    io.printf("%qi", ll);
    io.printf("%qo", ull);
    io.printf("%qu", ull);
    io.printf("%qx", ull);
    io.printf("%qX", ull);
    io.printf("%qn", lln);
    io.printf("%Ld", ll);
    io.printf("%Li", ll);
    io.printf("%Lo", ull);
    io.printf("%Lu", ull);
    io.printf("%Lx", ull);
    io.printf("%LX", ull);
    scanf("%qd", llp);
    scanf("%qi", llp);
    scanf("%qo", ullp);
    scanf("%qu", ullp);
    scanf("%qx", ullp);
    scanf("%qX", ullp);
    scanf("%qn", lln);
    scanf("%Ld", llp);
    scanf("%Li", llp);
    scanf("%Lo", ullp);
    scanf("%Lu", ullp);
    scanf("%Lx", ullp);
    scanf("%LX", ullp);
}
