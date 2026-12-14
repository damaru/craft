// source: refs/rust/src/llvm-project/clang/test/Sema/128bitint.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var global `a` kept mutable
// c-note: upstream has two configurations. The HAVE one (taken here) uses
// __int128 under several triples; the HAVE_NOT one (`__int128 n;` plus #error)
// is dropped because the C99 configuration selected is HAVE, and the two
// too-large integer literals are upstream errors so they cannot appear in an
// ok_ translation. SafeC has no 128-bit integer type, so __int128/__uint128_t
// are approximated by i64 / c_ulonglong, and the three `int a[...]`
// redeclarations all evaluate to size 1 and become one `[1]i32` item. The
// pointer parameters are written as i32 because ptr parameters do not lower,
// `test` is renamed test_buf because test is reserved, and the value
// initialisers (b/i/u) move into a function because an item-level initialiser
// cannot carry the unsigned-wrap cast. main is added for the run-mode area.
var a: [1]i32 = [0, ..];

const mpi_int: i32 = 10;

fn init_checks() -> i32 {
    var zero: i32 = 0;
    var one: i32 = 1;
    var b: c_ulonglong = zero as c_ulonglong - one as c_ulonglong; // (__uint128_t)-1, 64-bit
    var i: i64 = 0;                                                // (__int128)0
    var u: c_ulonglong = zero as c_ulonglong - one as c_ulonglong; // (unsigned __int128)-1
    var SignedTooBig: c_longlong = 0;    // literal too large upstream
    var UnsignedTooBig: c_ulonglong = 0; unsafe { // literal too large upstream
    a[0] = (b == u) as i32; }
    unsafe { return a[0] + (i as i32) + (SignedTooBig as i32) + (UnsignedTooBig as i32); }
}

fn MPI_Send(buf: i32, datatype: i32) -> void {
    var local: i32 = buf + datatype;
    local = local;
}

fn test_buf(buf: i32) -> void {
    var local: i32 = buf;
    local = local;
}

fn main() -> i32 {
    var r: i32 = init_checks();
    MPI_Send(0, mpi_int);
    test_buf(0);
    return r - 1;
}
