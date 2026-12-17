// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021120-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the token-pasting macros DECLARE/COPYIN/ADD/COPYOUT (which name
// c-note: 32 scalar variables each) are replaced by 32-element arrays d and f
// c-note: and loops performing the same copies/adds; the volatile qualifiers
// c-note: are dropped (no SafeC spelling) and global array accesses are
// c-note: inside unsafe. The comma expression in main's first loop is split
// c-note: into two statements.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
var gd: [32]f64 = [0.0, ..];
var gf: [32]f32 = [0.0, ..];
fn foo(n: i32) -> void {
    unsafe {
        var d: [32]f64 = [0.0, ..];
        var f: [32]f32 = [0.0, ..];
        var j: i32 = 0;
        j = 0;
        while (j < 32) {
            d[j] = gd[j];
            j += 1;
        }
        for (var i: i32 = 0; i < n; i += 1) {
            j = 0;
            while (j < 32) {
                f[j] = gf[j];
                j += 1;
            }
            j = 0;
            while (j < 32) {
                d[j] += gd[j];
                j += 1;
            }
            j = 0;
            while (j < 32) {
                d[j] += gd[j];
                j += 1;
            }
            j = 0;
            while (j < 32) {
                d[j] += gd[j];
                j += 1;
            }
            j = 0;
            while (j < 32) {
                gf[j] = f[j];
                j += 1;
            }
        }
        j = 0;
        while (j < 32) {
            gd[j] = d[j];
            j += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        for (var i: i32 = 0; i < 32; i += 1) {
            gd[i] = i as f64;
            gf[i] = i as f32;
        }
    }
    foo(1);
    unsafe {
        for (var i: i32 = 0; i < 32; i += 1) {
            if (gd[i] != ((i * 4) as f64) || gf[i] != (i as f32)) {
                abort();
            }
        }
    }
    exit(0);
    return 0;
}
