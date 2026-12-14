// source: refs/rust/src/llvm-project/clang/test/Sema/attr-args.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `a` became const
// c-note: upstream is -fsyntax-only -verify: attributes that take no
// arguments are given one (noreturn, always_inline, cdecl, const,
// fastcall, restrict, nothrow, stdcall, used, unused, weak), malloc is
// given 3/bad/non-function/ambiguous/wrong-index arguments, and
// format_arg/alloc_size indices are out of bounds. SafeC has no
// attributes, so every attribute is dropped and each function is kept as
// a plain stub with its C signature massaged to the lowering subset:
// void * results/parameters become usize (pointers do not lower), the
// inline/overloadable spellings are dropped, and the deliberately
// erroneous malloc argument forms are removed so the file is well
// formed. main added; the C test has none.
const a: i32 = 0;
fn func_a(p: usize, a_: i32) -> void { }
fn func_b(a_: i32) -> void { }
fn ambigious_func(p: usize) -> void { }
fn f1() -> usize { return 0; }
fn f2() -> usize { return 0; }
fn f3() -> usize { return 0; }
fn f4() -> usize { return 0; }
fn f5() -> usize { return 0; }
fn f6_a() -> usize { return 0; }
fn f6_b() -> usize { return 0; }
fn f6_c() -> usize { return 0; }
fn f6_d() -> usize { return 0; }
fn f6_e() -> usize { return 0; }
fn f6_f() -> usize { return 0; }
fn f6_g() -> usize { return 0; }
fn f6_h() -> usize { return 0; }
fn f6_i() -> usize { return 0; }
fn f7() -> usize { return 0; }
fn f8() -> usize { return 0; }
fn f9() -> usize { return 0; }
fn f10() -> usize { return 0; }
fn f11() -> usize { return 0; }
fn test_() -> void { }
fn test2(a_: i32) -> void { }
fn gh159080_a() -> void { }
fn gh159080_b() -> usize { return 0; }
fn gh159080_c() -> void { }
fn gh159080_d() -> usize { return 0; }

fn main() -> i32 {
    func_a(0, a);
    func_b(a);
    ambigious_func(0);
    test_( );
    test2(a);
    gh159080_a();
    gh159080_c();
    return (f1() + f2() + f3() + f4() + f5() + f6_a() + f6_b() + f6_c()
          + f6_d() + f6_e() + f6_f() + f6_g() + f6_h() + f6_i() + f7()
          + f8() + f9() + f10() + f11() + gh159080_b() + gh159080_d()) as i32;
}
