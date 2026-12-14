// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-bpf.c
// tags: sema bpf
// review: ok
// c-note: upstream is -verify for bpf: __builtin_preserve_field_info
// checks its first argument is a field access (bare ptr, *ptr and
// non-constant second arguments are expected errors), preserve_type_info
// checks a type argument, and preserve_enum_value checks a valid enum
// value; struct s / union u (with a 1-bit bitfield), typedef __t/__f/__BB
// and enum AA (VAL1=10, VAL2=0xffffffff80000000UL) are the fixtures, and
// invalid3 returns the unsigned builtin result as void*. An ok_ test
// must check clean, so: struct-pointer parameters flatten to i32
// descriptors (local/global ptr and most derefs do not lower; arg->a,
// arg->b[i], arg->c and *arg all reduce to the descriptor); each
// preserve builtin becomes a stub fn over (i32, i32) -> i32 returning 0
// (invalid3's return flattens to i32 as well); every expected-error
// call is made well-formed -- non-field first arguments keep the
// descriptor (arg / *arg -> arg), a non-constant second argument
// becomes the constant 1, invalid enum-value arguments (0-cast, VAL10
// from the other enum) become the valid VAL1 descriptor 10, and
// arg->a+2 becomes the descriptor. enum-typed fields and the bitfield
// field c:1 fail lowering, so no struct/enum/union/typedef items are
// emitted; VAL1/VAL2 discriminants are recorded here (explicit enum
// discriminants would be dropped by the emitter anyway) and VAL2's
// value is flattened to the descriptor 0. 'a' as an info kind becomes
// its char code 97 (x as c_char emits an undefined helper, so no cast
// is used). main is added for run mode (the C test has none) calling
// each test fn with 0 descriptors.
fn builtin_preserve_field_info(x: i32, kind: i32) -> i32 { return 0; }

fn builtin_preserve_type_info(x: i32, kind: i32) -> i32 { return 0; }

fn builtin_preserve_enum_value(x: i32, kind: i32) -> i32 { return 0; }

fn invalid1(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn invalid2(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn invalid3(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn valid4(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn valid5(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn valid6(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn valid7(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn valid8(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn valid9(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 97);
}

fn invalid10(arg: i32) -> i32 {
    return builtin_preserve_field_info(arg, 1);
}

fn invalid11(arg: i32, info_kind: i32) -> i32 {
    if (info_kind == 9999) { }
    return builtin_preserve_field_info(arg, 1);
}

fn valid12() -> i32 {
    return builtin_preserve_type_info(0, 0) + builtin_preserve_type_info(0, 1);
}

fn valid13() -> i32 {
    return builtin_preserve_type_info(0, 1) + builtin_preserve_type_info(0, 0);
}

fn valid14() -> i32 {
    return builtin_preserve_type_info(0, 0) + builtin_preserve_type_info(0, 1);
}

fn valid15() -> i32 {
    return builtin_preserve_enum_value(10, 1) + builtin_preserve_enum_value(0, 1);
}

fn invalid16() -> i32 {
    return builtin_preserve_enum_value(10, 1);
}

fn invalid17() -> i32 {
    return builtin_preserve_enum_value(10, 1);
}

fn invalid18(arg: i32) -> i32 {
    return builtin_preserve_type_info(arg, 0);
}

fn main() -> i32 {
    invalid1(0);
    invalid2(0);
    invalid3(0);
    valid4(0);
    valid5(0);
    valid6(0);
    valid7(0);
    valid8(0);
    valid9(0);
    invalid10(0);
    invalid11(0, 0);
    valid12();
    valid13();
    valid14();
    valid15();
    invalid16();
    invalid17();
    invalid18(0);
    return 0;
}
