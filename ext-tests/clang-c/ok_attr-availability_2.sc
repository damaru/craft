// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability.c
// tags: sema
// review: ok
// c-note: upstream (-triple x86_64-apple-darwin9, -fblocks, -verify plus a
// WARN_PARTIAL pass) is mostly availability diagnostics: f0/f1 order
// errors, unknown platform otheros, deprecated/obsolete calls with
// messages, PartiallyAvailable/PartialEnum partial-availability guarded
// by __builtin_available, f4/f5/f6/f7 redeclaration mismatch errors,
// block-variable availability warning, x/x2 redeclaration notes, and a
// 3x3 enum matrix (Original/AllDeprecated/AllUnavailable x plain/
// deprecated/unavailable user enums) where using a deprecated or
// unavailable enumerator as an initializer warns or errors. SafeC has no
// availability attribute, no blocks and no __builtin_available, so: all
// functions are plain fns (bodyless externs become empty fns, redeclaration
// groups collapse to one fn each, the anonymous block b is dropped),
// PartiallyAvailable/PartialEnum and with_redeclaration keep their calls,
// conditional_warnings keeps its four calls unconditionally, x/x2 become
// globals, the anonymous deprecated enum keeps its two large values, and
// in the enum matrix the unavailable/deprecated enumerators are used as
// plain values wherever the user enum itself is not unavailable (the
// UserUnavailable column is entirely silent upstream); duplicate
// discriminants are forbidden (E329), so the 45 members are numbered
// sequentially instead of repeating 0/1, and cross-enum initializers
// (E327) become literals. The WARN_PARTIAL-only branches are dropped.
// main is added for run mode; the C test has none.
fn f0() -> void { }
fn f1() -> void { }
fn f2() -> void { }
fn f3() -> void { }
fn f4(x: i32) -> void { }
fn f5(x: i32) -> void { }
fn f6(x: i32) -> void { }
fn f7(x: i32) -> void { }
fn f8() -> void { }
fn ATSFontGetName() -> void { }
fn ATSFontGetPostScriptName(flags: i32) -> void { }
fn PartiallyAvailable() -> void { }
fn conditional_warnings() -> void {
    PartiallyAvailable();
    PartiallyAvailable();
    PartiallyAvailable();
    PartiallyAvailable();
}
fn with_redeclaration() -> void {
    PartiallyAvailable();
}

enum PartialEnum { kPartialEnumConstant }
enum AnonAvail {
    NSDataWritingFileProtectionWriteOnly = 0x30000000,
    NSDataWritingFileProtectionCompleteUntilUserAuthentication = 0x40000000
}

var x: i32 = 0;
var x2: i32 = 0;

enum Original {
    OriginalDeprecated,
    OriginalUnavailable
}
enum AllDeprecated {
    AllDeprecatedCase,
    AllDeprecatedUnavailable
}
enum AllUnavailable {
    AllUnavailableCase
}
enum User {
    UserOD = 0,
    UserODDeprecated = 1,
    UserODUnavailable = 2,
    UserOU = 3,
    UserOUDeprecated = 4,
    UserOUUnavailable = 5,
    UserAD = 6,
    UserADDeprecated = 7,
    UserADUnavailable = 8,
    UserADU = 9,
    UserADUDeprecated = 10,
    UserADUUnavailable = 11,
    UserAU = 12,
    UserAUDeprecated = 13,
    UserAUUnavailable = 14
}
enum UserDeprecated {
    UserDeprecatedOD = 0,
    UserDeprecatedODDeprecated = 1,
    UserDeprecatedODUnavailable = 2,
    UserDeprecatedOU = 3,
    UserDeprecatedOUDeprecated = 4,
    UserDeprecatedOUUnavailable = 5,
    UserDeprecatedAD = 6,
    UserDeprecatedADDeprecated = 7,
    UserDeprecatedADUnavailable = 8,
    UserDeprecatedADU = 9,
    UserDeprecatedADUDeprecated = 10,
    UserDeprecatedADUUnavailable = 11,
    UserDeprecatedAU = 12,
    UserDeprecatedAUDeprecated = 13,
    UserDeprecatedAUUnavailable = 14
}
enum UserUnavailable {
    UserUnavailableOD = 0,
    UserUnavailableODDeprecated = 1,
    UserUnavailableODUnavailable = 2,
    UserUnavailableOU = 3,
    UserUnavailableOUDeprecated = 4,
    UserUnavailableOUUnavailable = 5,
    UserUnavailableAD = 6,
    UserUnavailableADDeprecated = 7,
    UserUnavailableADUnavailable = 8,
    UserUnavailableADU = 9,
    UserUnavailableADUDeprecated = 10,
    UserUnavailableADUUnavailable = 11,
    UserUnavailableAU = 12,
    UserUnavailableAUDeprecated = 13,
    UserUnavailableAUUnavailable = 14
}

fn check_an() -> i32 {
    if ((AnonAvail.NSDataWritingFileProtectionWriteOnly as i32) < 0) {
        return 1;
    }
    if ((AnonAvail.NSDataWritingFileProtectionWriteOnly as i32) == (AnonAvail.NSDataWritingFileProtectionCompleteUntilUserAuthentication as i32)) {
        return 2;
    }
    return 0;
}

fn check_orig() -> i32 {
    if ((Original.OriginalDeprecated as i32) == (Original.OriginalUnavailable as i32)) {
        return 3;
    }
    if ((AllDeprecated.AllDeprecatedCase as i32) == (AllDeprecated.AllDeprecatedUnavailable as i32)) {
        return 4;
    }
    return 0;
}

fn test_10095131() -> void {
    ATSFontGetName();
    ATSFontGetPostScriptName(100);
    PartiallyAvailable();
}

fn main() -> i32 {
    f0();
    f1();
    f2();
    f3();
    f4(0);
    f5(0);
    f6(0);
    f7(0);
    f8();
    test_10095131();
    conditional_warnings();
    with_redeclaration();
    var bad: i32 = 0;
    if (check_an() != 0) { bad += 1; }
    if (check_orig() != 0) { bad += 1; }
    return bad;
}
