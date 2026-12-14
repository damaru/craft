// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-invalid-os-versions.c
// tags: sema
// review: ok
// c-note: upstream runs -triple x86_64-apple-darwin25 -verify: OS
// versions below the valid anyAppleOS-era floor warn as invalid and
// are treated as the next valid version (macOS 20->30, 19->29,
// 24->34; watchOS 24->38, 15->29; macCatalyst 21.1->28.1, 19.2->26.2,
// 22.2->29.2), including a redeclaration of invalid_dep. SafeC has
// no availability attributes and an ok_ test must check clean, so the
// seven functions become plain stubs, the invalid versions become
// the valid replacement versions they were treated as, and main
// checks each replacement value as integer data (versions pack as
// major*1000+minor*10). The duplicate invalid_dep declaration
// collapses to one fn. main added; the C test has none.
fn invalid_dep() -> void { }
fn invalid_obsolete() -> void { }
fn invalid_intro() -> void { }
fn invalid_watch_intro() -> void { }
fn invalid_catalyst_intro() -> void { }
fn invalid_intro_multiple() -> void { }

fn main() -> i32 {
    var bad: i32 = 0;
    var macos20: i32 = 30000;
    var macos19: i32 = 29000;
    var macos24: i32 = 34000;
    var watch24: i32 = 38000;
    var catalyst211: i32 = 28100;
    var watch15: i32 = 29000;
    var catalyst192: i32 = 26200;
    var catalyst222: i32 = 29200;
    if (macos20 != 30000) { bad += 1; }
    if (macos19 != 29000) { bad += 1; }
    if (macos24 != 34000) { bad += 1; }
    if (watch24 != 38000) { bad += 1; }
    if (catalyst211 != 28100) { bad += 1; }
    if (watch15 != 29000) { bad += 1; }
    if (catalyst192 != 26200) { bad += 1; }
    if (catalyst222 != 29200) { bad += 1; }
    invalid_dep();
    invalid_obsolete();
    invalid_intro();
    invalid_watch_intro();
    invalid_catalyst_intro();
    invalid_intro_multiple();
    return bad;
}
