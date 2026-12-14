// source: refs/rust/src/llvm-project/clang/test/Parser/namelookup-anonymous-struct.c
// tags: parser namelookup
// review: ok
// c-note: upstream is -verify with one expected-error: struct GH31295 has an
// anonymous struct member {int x;} and then int arr[sizeof(x)] - the promoted
// member x is not in scope for the array bound, so undeclared identifier.
// SafeC has no anonymous struct members and no sizeof on fields, struct field
// that is an array fails E600-slice, and block-scoped/inner types are limited,
// so the anonymous member becomes a named field u: GH31295_u {x: i32} and arr
// becomes a scalar lane field arr10: i32 holding the bound value 0 (well
// formed shape: the error case is made valid by naming the member and using
// a constant bound instead of sizeof(x)). main added (C none) checks fields.
struct GH31295_u { x: i32 }
struct GH31295 { u: GH31295_u, arr10: i32 }
fn main() -> i32 {
    var v: GH31295 = GH31295 { u: GH31295_u { x: 7 }, arr10: 0 };
    if (v.u.x != 7) { return 1; }
    return v.arr10;
}
