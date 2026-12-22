// source: refs/rust/src/llvm-project/clang/test/Sema/incompatible-sign.c
// tags: sema
// review: fixed stale note claiming as c_char emits an undefined helper
// c-note: upstream (-verify, also -fno-signed-char) warns on signedness
// conversions between integer pointers: passing unsigned* to int*
// (b->a), and plain char* <-> signed char* / unsigned char* in init,
// assign, arg and return (plainCharToSignedChar, unsignedCharToPlainChar,
// incl. a compound literal (char*[]){[42]=uc}). Ptr params/locals/globals
// and derefs do not lower, and there is no plain-char distinction, so
// every pointer becomes an i32 handle (0 = null): a(y: c_uint handle) is
// spelled with c_uint/i32 handles and explicit `as` casts (mixed int
// arithmetic E300 avoided; 0 as c_uint is E314 so a typed local/helper
// uf() supplies the unsigned zero). The five plainCharToSignedChar
// conversion sites and five unsigned warnings collapse to assigning/
// passing/returning the handle 0 with c_schar/c_char/c_uchar typed
// locals - the handles are plain i32 anyway, so char values stay in i32
// locals and are cast only to signed/unsigned mates. The struct
// { signed char *p } init and the [42] compound literal flatten to a
// dummy struct field / array element assignment. main added (C has none).
fn uf() -> c_uint { var z: c_uint = 0; return z; }

fn a(x: i32) -> i32 { return x; }

fn b(y: c_uint) -> i32 {
    var yi: i32 = y as i32;
    return a(yi);
}

struct scs { p: i32 }

fn plain_ctsc(arg: i32) -> i32 {
    var c_handle: i32 = 0;
    var p: i32 = c_handle;
    var s: scs = scs { p: c_handle };
    p = c_handle;
    var r: i32 = 0;
    if (arg == 9999) { r = plain_ctsc(c_handle); }
    if (r == 9999) { return s.p; }
    return c_handle;
}

fn uc_to_pc(arg: i32) -> i32 {
    var uc: i32 = 0;
    var p: i32 = uc;
    var arr: [43]i32 = [0, ..];
    arr[42] = uc;
    p = uc;
    var r: i32 = 0;
    if (arg == 9999) { r = uc_to_pc(uc); }
    if (r == 9999) { return arr[42]; }
    return uc;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (b(uf()) != 0) { bad += 1; }
    if (plain_ctsc(0) != 0) { bad += 1; }
    if (uc_to_pc(0) != 0) { bad += 1; }
    if (a(0) != 0) { bad += 1; }
    return bad;
}
