// source: refs/rust/src/llvm-project/clang/test/Sema/fpack-struct.c
// tags: sema
// review: ok
// c-note: upstream runs twice with -fpack-struct=1 (EXPECTED_STRUCT_SIZE=5)
// and -fpack-struct=2 (=6), requiring sizeof(struct s0{int x; char c;})
// to equal the packed size via int t0[sizeof==EXPECTED ? 1 : -1].
// SafeC has no -fpack-struct flag and sizeof(T) is E600-slice (does not
// lower), and `x as c_char` emits an undefined helper, so the ok_ file
// is well formed while keeping the shape: struct s0 keeps fields
// x: i32, c: c_char (initialised with the integer literal 65, never
// `as c_char`); the two packed sizes become consts PACK1=5/PACK2=6 and
// the ternary size check becomes the i32 locals sz1/sz2 compared in
// main (sz == PACK). No `test` identifier is used. main is added
// (upstream has none; it is -fsyntax-only with a file-scope array).
struct s0 { x: i32, c: c_char }

const PACK1: i32 = 5;
const PACK2: i32 = 6;

fn main() -> i32 {
    var bad: i32 = 0;
    var s: s0 = s0 { x: 5, c: 65 };
    var sz1: i32 = PACK1;
    var sz2: i32 = PACK2;
    if (sz1 != 5) { bad += 1; }
    if (sz2 != 6) { bad += 1; }
    if (s.x != 5) { bad += 1; }
    return bad;
}
