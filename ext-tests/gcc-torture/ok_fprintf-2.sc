// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/fprintf-2.c
// tags: portable c99 needs-libc needs-cpp
// c-note: The local header gcc_tmpnam.h is inlined by hand (gcc_tmpnam wraps
// c-note: tmpnam and skips a leading backslash). Unused fprintf/fclose/remove
// c-note: results are kept in named locals as in the C calls.
extern "C" {
    type FILE;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn fopen(path: ptr const c_char, mode: ptr const c_char) -> ptr FILE;
    fn fclose(f: ptr FILE) -> c_int;
    fn fscanf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn perror(s: ptr const c_char) -> void;
    fn remove(p: ptr const c_char) -> c_int;
    fn tmpnam(s: ptr c_char) -> ptr c_char;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
fn gcc_tmpnam(s: ptr c_char) -> ptr c_char {
    var ret: ptr c_char = tmpnam(s);
    unsafe {
        if (*ret == '\\' as c_char) {
            ret = ret + 1;
        }
    }
    return ret;
}
fn main() -> i32 {
    var tmpfname: ptr c_char = gcc_tmpnam(null);
    var f: ptr FILE = fopen(tmpfname, "w");
    if (f == null) {
        perror("fopen for writing");
        return 1;
    }
    var d1: c_int = fprintf(f, "1");
    var d2: c_int = fprintf(f, "%c", '2' as c_int);
    var d3: c_int = fprintf(f, "%c%c", '3' as c_int, '4' as c_int);
    var d4: c_int = fprintf(f, "%s", "5");
    var d5: c_int = fprintf(f, "%s%s", "6", "7");
    var d6: c_int = fprintf(f, "%i", 8);
    var d7: c_int = fprintf(f, "%.1s\n", "9x");
    var d8: c_int = fclose(f);
    f = fopen(tmpfname, "r");
    if (f == null) {
        perror("fopen for reading");
        var dr1: c_int = remove(tmpfname);
        return 1;
    }
    var buf: [12]c_char = [0, ..];
    var sr: c_int = fscanf(f, "%s", (&buf[0]) as ptr c_char);
    if (sr != 1) {
        perror("fscanf");
        var d9: c_int = fclose(f);
        var dr2: c_int = remove(tmpfname);
        return 1;
    }
    var d10: c_int = fclose(f);
    var dr3: c_int = remove(tmpfname);
    if (strcmp((&buf[0]) as ptr const c_char, "123456789") != 0) {
        abort();
    }
    return 0;
}
