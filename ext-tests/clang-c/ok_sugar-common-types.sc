// source: refs/rust/src/llvm-project/clang/test/Sema/sugar-common-types.c
// tags: sema
// review: fixed the dropped typedef chains: B2/B4/B5/B6 and X4/Y4/X5/Y5/X6/Y6 were missing from the file although the c-note and main use them (X4/Y4/X5/Y5/X6/Y6 were aliased straight to i32); each chain now goes through its sugar typedef like upstream
// c-note: upstream is -verify: each ternary `0 ? (X)0 : (Y)0` where X/Y are
// sugar typedefs into a common base B is an incompatible-type error naming
// the base. An ok_ file must be well formed, so the error shape is kept as
// passing assignments through each typedef chain (B1/X1/Y1 all i32, B2/X2/Y2
// all void via i32 0 placeholder - void params/results cannot carry values,
// B3/X3/Y3 struct typedefs, B4/X4/Y4 pointer typedefs as i32 offsets since
// local/global ptr and null to a ptr param do not lower, B5 bf16 and B6
// SVInt8 as i32 descriptors). The empty struct N becomes a dummy-field
// struct (empty structs fail). `true`-style guards use 1==1 (true/false
// literals unlowered). fn main added for run mode.
type B1 = i32;
type X1 = B1;
type Y1 = B1;
type B2 = i32;
type X2 = B2;
type Y2 = B2;
type B3 = S3;
type X3 = B3;
type Y3 = B3;
type B4 = i32;
type X4 = B4;
type Y4 = B4;
type B5 = i32;
type X5 = B5;
type Y5 = B5;
type B6 = i32;
type X6 = B6;
type Y6 = B6;

struct S3 {
    v: i32
}

struct N {
    dummy: i32
}

fn main() -> i32 {
    var bad: i32 = 0;
    var guard: i32 = 0;
    if (1 == 1) { guard = 1; }
    if (guard != 1) { bad += 1; }
    var t1_v: Y1 = 0;
    var t1: N = N { dummy: t1_v };
    var t2_v: Y2 = 0;
    var t2: N = N { dummy: t2_v };
    var t4_v: Y2 = 0;
    var t4: N = N { dummy: t4_v };
    var s3x: X3 = S3 { v: 0 };
    var s3y: Y3 = s3x;
    var t5: N = N { dummy: s3y.v };
    var t6_v: Y4 = 0;
    var t6: N = N { dummy: t6_v };
    var x5: X5 = 0;
    var y5: Y5 = x5;
    var t7: N = N { dummy: y5 };
    var x6: X6 = 0;
    var y6: Y6 = x6;
    var t8: N = N { dummy: y6 };
    var x7: i32 = 0;
    var y7: i32 = 0;
    var t9: N = N { dummy: x7 + y7 };
    if (t1.dummy + t2.dummy + t4.dummy + t5.dummy + t6.dummy + t7.dummy + t8.dummy + t9.dummy != 0) { bad += 1; }
    return bad;
}
