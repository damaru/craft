// source: refs/rust/src/llvm-project/clang/test/Sema/attr-bounded.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream (-fsyntax-only only): the file
// declares OpenBSD's bounded attribute in its four forms (__buffer__,
// __string__, __size__, __minbytes__) over the ssize_t/size_t/FILE typedefs.
// SafeC has no __bounded__ attribute and no bodiless declarations outside a
// compiler-provided unit, so the attribute (which only states which
// argument bounds which pointer) is dropped and each function is an empty
// fn with the same typed parameters; void * becomes the i32 descriptor 0
// and buffers become str descriptors, since ptr parameters do not lower.
// The typedefs keep their C widths as type aliases. main is added for run
// mode; the C test has none.
type ssize_t = c_long;
type size_t = usize;
struct FILE { x: i32 }
type file_t = FILE;

fn read_file(fd: i32, buf: i32, count: size_t) -> ssize_t {
    return 0;
}

fn readlink(path: str, buf: str, count: size_t) -> i32 {
    return 0;
}

fn fread(ptr_arg: i32, size: size_t, nmemb: size_t, stream: file_t) -> size_t {
    return 0;
}

fn getwd(buf: str) -> str {
    return buf;
}

fn main() -> i32 {
    return 0;
}
