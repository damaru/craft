// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-asm.c
// tags: sema riscv
// review: fixed E401/ISS-173 migration: the 12 read-only register globals became const
// c-note: upstream -verify (riscv32/64) checks inline asm clobber lists
// naming every x/f register, and global register variables (i1 error:
// size of x1 mismatches char; ll2/i2 under riscv32; l3,ra,sp,gp,tp,a7,
// s11,t5 vars; f1 error: f-register unsuitable for globals). SafeC has
// no asm, no register variables, and global ptr vars (gp/tp as
// `int *`/`char *`) do not lower, so: asm statements are dropped (bodies
// of i/f kept as plain empty fns, same names), the `#if __riscv_xlen==32`
// pair (ll2,i2) is kept once (64-bit spellings as c_longlong/i32, see
// below), char/long register vars become plain var globals (i1 as
// c_char would emit an undefined helper, so i1 uses i32; gp/tp ptr
// globals become i32 lane globals), and f1 becomes an i32 global. The
// upstream errors are not reproduced; the file is well formed keeping
// every name. main added (C has none); it sums the globals, which are
// all 0, so it returns 0.
const i1: i32 = 0;
const ll2: c_longlong = 0;
const i2: i32 = 0;
const l3: c_long = 0;
const ra_: c_long = 0;
const sp_: c_long = 0;
const gp: i32 = 0;
const tp: i32 = 0;
const a7: c_long = 0;
const s11: c_long = 0;
const t5: c_long = 0;
const f1: i32 = 0;

fn i() -> void { }
fn f() -> void { }

fn main() -> i32 {
    i();
    f();
    return i1 + i2 + gp + tp + f1;
}
