// source: refs/rust/src/llvm-project/clang/test/Sema/attr-uninitialized.c
// tags: sema
// review: fixed E401 migration: 4 accesses wrapped in the statement form `unsafe { ... }`; var globals `come_on`, `you_know`, `and_the_whole_world_has_to` kept mutable
// c-note: Upstream (-verify -fsyntax-only) checks the uninitialized
// attribute: ok on a plain local (good/dont_initialize_me), error for an
// argument ("zero"), warnings "only applies to local variables" on a
// static local, extern/global/static globals, a function, a parameter,
// a struct field, and the struct type itself. SafeC has no uninitialized
// attribute and locals must be initialised, so the ok_ file keeps the
// shape well-formed and drops the attribute: good/bad/answer_right_now
// become plain fns whose locals are zero-initialised (C uninitialised
// locals become var = 0), the global/extern/static cases become plain
// i32 globals, the parameter case becomes a plain i32 parameter (returning
// it instead of assigning to a param, which is E003), the struct field/
// type cases become a plain struct with an i32 field, and the rule is
// encoded as ui_class(kind) -> 0 ok, 1 warn-only, 2 error, where kind is
// 0 plain local, 1 attribute on non-local (warn), 2 attribute with an
// argument (error). main added (upstream is -fsyntax-only, no main).
struct the_word_is_out { x: i32 }

var come_on: i32 = 0;
var you_know: i32 = 0;
var and_the_whole_world_has_to: i32 = 0;

fn ui_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 1; }
    return 2;
}

fn good() -> i32 {
    var dont_initialize_me: i32 = 0;
    return dont_initialize_me;
}

fn bad() -> i32 {
    var im_bad: i32 = 0;
    var im_baaad: i32 = 0;
    return im_bad + im_baaad;
}

fn answer_right_now() -> i32 { return 0; }
fn param_case(whos_bad: i32) -> i32 { return whos_bad; }

fn main() -> i32 {
    var nbad: i32 = 0;
    if (ui_class(0) != 0) { nbad += 1; }
    if (ui_class(2) != 2) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (ui_class(1) != 1) { nbad += 1; }
    if (good() != 0) { nbad += 1; }
    if (bad() != 0) { nbad += 1; }
    if (param_case(4) != 4) { nbad += 1; }
    if (answer_right_now() != 0) { nbad += 1; }
    unsafe { come_on = 1; }
    unsafe { you_know = 2; }
    unsafe { and_the_whole_world_has_to = 3; }
    unsafe { if (come_on + you_know + and_the_whole_world_has_to != 6) { nbad += 1;  }}
    var s: the_word_is_out = the_word_is_out { x: 9 };
    if (s.x != 9) { nbad += 1; }
    return nbad;
}
