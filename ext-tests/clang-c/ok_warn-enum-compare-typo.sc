// source: refs/rust/src/llvm-project/clang/test/Sema/warn-enum-compare-typo.c
// tags: sema warn-enum-compare-typo
// review: ok
// c-note: upstream warns when a comparison in an enumerator looks like a
// typo for a shift (PossibleTypoLeft/Right/BitwiseOr/And, Bad1..Bad6,
// FlagTypo1..4) and does not warn on direct-init, arithmetic-context,
// explicit-cast, or diagnostic-ignored forms (NoWarningOn*, Ok7). SafeC
// enums keep only member names: explicit discriminants are dropped by the
// emitter (implicit order + consts), and an item-level const initializer
// cannot be a shift. The shifted/direct discriminants become named i32
// consts (1<<0=1, 1>>0=1, 1<<1=2, FlagCombo=3, FlagAnd=0, arith D/E/F/G
// folded), and the comparison-valued discriminants (Bad*, FlagTypo*,
// Ok1..Ok6, Ignored3) become if-expression locals in main keeping the
// comparison shape (their 0/1 values are asserted there). The warnings
// themselves have no SafeC counterpart -- no diagnostic is expected. The
// #pragma clang diagnostic push/ignored/pop around IGNORED is dropped
// (no pragma in SafeC); its members keep the Ok7 shift shape. main is
// added asserting the values (no main upstream).
enum PossibleTypoLeft { Val1, Bad1, Bad2, Bad3 }
enum PossibleTypoRight { Val2, Bad4, Bad5, Bad6 }
enum PossibleTypoBitwiseOr { FlagA, FlagB, FlagCombo, FlagTypo1, FlagTypo2 }
enum PossibleTypoBitwiseAnd { FlagAnd, FlagTypo3, FlagTypo4 }
enum NoWarningOnDirectInit { A, B, Ok1, Ok2 }
enum NoWarningOnArith { D, E, F, G, Ok3, Ok4 }
enum NoWarningOnExplicitCast { Bit1, Ok5 }
enum NoWarningOnNoneBitShift { Bit2, Ok6 }
enum IGNORED { Ok7, Ignored3 }

const Val1_val: i32 = 1;
const Val2_val: i32 = 1;
const FlagA_val: i32 = 1;
const FlagB_val: i32 = 2;
const FlagCombo_val: i32 = 3;
const FlagAnd_val: i32 = 0;
const D_val: i32 = 1;
const E_val: i32 = 10;
const F_val: i32 = 9;
const G_val: i32 = 9;
const Bit1_val: i32 = 1;
const Bit2_val: i32 = 1;
const Ok7_val: i32 = 2;

fn main() -> i32 {
    var Bad1_val: i32 = if (1 < 2) { 1 } else { 0 };
    var Bad2_val: i32 = if (1 > 3) { 1 } else { 0 };
    var Bad3_val: i32 = if (1 > 3) { 1 } else { 0 };
    var Bad4_val: i32 = if (1 < 2) { 1 } else { 0 };
    var Bad5_val: i32 = if (1 > 3) { 1 } else { 0 };
    var Bad6_val: i32 = if (1 < 3) { 1 } else { 0 };
    var FlagTypo1_val: i32 = if (1 < 3) { 1 } else { 0 };
    var FlagTypo2_val: i32 = if (1 > 3) { 1 } else { 0 };
    var FlagTypo3_val: i32 = if (1 < 0) { 1 } else { 0 };
    var FlagTypo4_val: i32 = if (1 > 0) { 1 } else { 0 };
    var Ok1_val: i32 = if (1 < 2) { 1 } else { 0 };
    var Ok2_val: i32 = if (1 > 2) { 1 } else { 0 };
    var Ok3_val: i32 = if (1 < 10) { 1 } else { 0 };
    var Ok4_val: i32 = if (1 > 10) { 1 } else { 0 };
    var Ok5_tmp: i32 = if (1 < 2) { 1 } else { 0 };
    var Ok5_val: i32 = Ok5_tmp;
    var Ok6_val: i32 = if (3 < 2) { 1 } else { 0 };
    var Ignored3_val: i32 = if (1 < 10) { 1 } else { 0 };
    var bad: i32 = 0;
    if (PossibleTypoLeft.Val1 as i32 != 0) { bad += 1; }
    if (PossibleTypoLeft.Bad3 as i32 != 3) { bad += 1; }
    if (PossibleTypoRight.Bad6 as i32 != 3) { bad += 1; }
    if (PossibleTypoBitwiseOr.FlagTypo2 as i32 != 4) { bad += 1; }
    if (PossibleTypoBitwiseAnd.FlagTypo4 as i32 != 2) { bad += 1; }
    if (NoWarningOnDirectInit.Ok2 as i32 != 3) { bad += 1; }
    if (NoWarningOnArith.Ok4 as i32 != 5) { bad += 1; }
    if (NoWarningOnExplicitCast.Ok5 as i32 != 1) { bad += 1; }
    if (NoWarningOnNoneBitShift.Ok6 as i32 != 1) { bad += 1; }
    if (IGNORED.Ignored3 as i32 != 1) { bad += 1; }
    if (Val1_val != 1) { bad += 1; }
    if (Bad1_val != 1) { bad += 1; }
    if (Bad2_val != 0) { bad += 1; }
    if (Bad3_val != 0) { bad += 1; }
    if (Val2_val != 1) { bad += 1; }
    if (Bad4_val != 1) { bad += 1; }
    if (Bad5_val != 0) { bad += 1; }
    if (Bad6_val != 1) { bad += 1; }
    if (FlagA_val != 1) { bad += 1; }
    if (FlagB_val != 2) { bad += 1; }
    if (FlagCombo_val != 3) { bad += 1; }
    if (FlagTypo1_val != 1) { bad += 1; }
    if (FlagTypo2_val != 0) { bad += 1; }
    if (FlagAnd_val != 0) { bad += 1; }
    if (FlagTypo3_val != 0) { bad += 1; }
    if (FlagTypo4_val != 1) { bad += 1; }
    if (Ok1_val != 1) { bad += 1; }
    if (Ok2_val != 0) { bad += 1; }
    if (D_val != 1) { bad += 1; }
    if (E_val != 10) { bad += 1; }
    if (F_val != 9) { bad += 1; }
    if (G_val != 9) { bad += 1; }
    if (Ok3_val != 1) { bad += 1; }
    if (Ok4_val != 0) { bad += 1; }
    if (Bit1_val != 1) { bad += 1; }
    if (Ok5_val != 1) { bad += 1; }
    if (Bit2_val != 1) { bad += 1; }
    if (Ok6_val != 0) { bad += 1; }
    if (Ok7_val != 2) { bad += 1; }
    if (Ignored3_val != 1) { bad += 1; }
    return bad;
}
