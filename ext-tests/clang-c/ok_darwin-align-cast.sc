// source: refs/rust/src/llvm-project/clang/test/Sema/darwin-align-cast.c
// tags: sema
// review: ok
// c-note: upstream typedefs __darwin_size_t/__darwin_ssize_t/size_t/ssize_t,
// declares an empty `struct cmsghdr {}`, and in sendFileDescriptor declares
// an anonymous union with a char array sized by __DARWIN_ALIGN applied to
// sizeof(struct cmsghdr) and sizeof(int) (an expected-warning about the
// folded constant array). Empty structs fail in SafeC, so cmsghdr gets a
// dummy i32 field and is referenced only as a tag; the anonymous union and
// its char array become a flat [8]i32 local (struct-of-array does not
// lower), and the (char *) casts in __DARWIN_ALIGN are dropped because the
// macro only does integer align-up arithmetic -- local/global ptr and
// derefs do not lower, and null/integer-to-ptr casts likewise, so `data`
// (void *) is an i32 descriptor. The align computation is kept verbatim in
// helper darwin_align on c_ulong (__darwin_size_t spelled without a
// typedef): with __DARWIN_ALIGNBYTES = sizeof(__darwin_size_t)-1 = 7 on
// LP64, align(0)+align(4) = 0+8 = 8, matching the [8] buffer.
// sendFileDescriptor keeps its upstream name/signature (size_t spelled
// c_ulong, passed via a typed local since 0 as c_uint-style literals are
// E314) and returns 0 iff the computed control size is 8. main is added
// (C test has none).
struct cmsghdr { dummy: i32 }

fn darwin_align(p: c_ulong) -> c_ulong {
    var m: c_ulong = 7;
    return (p + m) & ~m;
}

fn sendFileDescriptor(fd: i32, data: i32, nbytes: c_ulong, sendfd: i32) -> i32 {
    var control: [8]i32 = [0, ..];
    var sz_hdr: c_ulong = 0;
    var sz_int: c_ulong = 4;
    var sz: c_ulong = darwin_align(sz_hdr) + darwin_align(sz_int);
    var expect: c_ulong = 8;
    if (fd != fd) { return 1; }
    if (data != data) { return 1; }
    if (nbytes != nbytes) { return 1; }
    if (sendfd != sendfd) { return 1; }
    if (control[0] != 0) { return 1; }
    if (sz != expect) { return 1; }
    return 0;
}

fn main() -> i32 {
    var n: c_ulong = 0;
    var bad: i32 = 0;
    if (sendFileDescriptor(0, 0, n, 0) != 0) { bad += 1; }
    return bad;
}
