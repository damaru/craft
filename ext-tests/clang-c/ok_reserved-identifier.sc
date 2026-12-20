// source: refs/rust/src/llvm-project/clang/test/Sema/reserved-identifier.c
// tags: sema
// review: fixed E401/ISS-173 migration: read-only global __1v became const
// c-note: upstream is a -Wreserved-identifier matrix: names starting with
// __, or _ followed by a capital, or _ at global scope warn, with system-
// header macros and redeclarations explicitly not warning, a lone `_` not
// warning, struct-field and typedef names judged too, and labels under the
// same reserved rules. SafeC has no such warning and no system-header
// macros, and an ok_ file must check and run, so the identifier names are
// kept literally (SafeC accepts _-prefixed names) and the warn/no-warn
// outcome is encoded as data: is_reserved(name_class) returns 1 exactly
// for the warn cases (double-underscore, _+capital, _ at global scope) and
// 0 for the no-warn cases (__I_AM_A_SYSTEM_MACRO/SOME_SYSTEM_MACRO from the
// -isystem header via a puts call, foo__ (double underscore not leading),
// _bar-style distinction kept, lone _, _field-as-field-member,
// _not_reserved local, plain ok names, and the _strdup redeclaration); the
// goto/label pair __reserved/_not_reserved becomes a labelled loop whose
// label is _reserved_loop, and the function-pointer / void*_ decls become
// i32 descriptors (ptr-to-fn and ptr locals do not lower, use integers).
// Empty structs fail (struct __babar gets a dummy i32 field f), enum-typed
// fields fail (enum __menu kept as enum, its enumerators __some/_Other/
// _other kept, fields are i32), block-scoped type in a param (struct
// _preserved {int a;} r in func's prototype) is E399 so it becomes a real
// item-level struct _preserved_fn, and the compound literal
// (struct _reserved){1} returned by cunf becomes a var + return. A cinclude
// puts stands in for the system macro call (__I_AM_A_SYSTEM_MACRO dropped
// as a name, kept as the call shape). fn main added (the C test has none);
// it calls the kept fns and checks the reserved-class table.
enum __menu { __some, _Other, _other }
struct __babar { f: i32 }
struct _Typedef { _Field: i32, _field: i32 }
struct _reserved { a: i32 }
struct _preserved_fn { a: i32 }

const __1v: i32 = 0;
var _dummy_ptr: i32 = 0;

use io = cinclude("stdio.h");

fn is_reserved(cls: i32) -> i32 {
    if (cls == 0) {
        return 1;
    }
    if (cls == 1) {
        return 1;
    }
    if (cls == 2) {
        return 1;
    }
    return 0;
}

fn foo__bar() -> i32 {
    return 0;
}

fn _bar(v: i32) -> i32 {
    return v;
}

fn _Bar(v: i32) -> i32 {
    return v;
}

fn _foo(v: i32) -> i32 {
    return v;
}

fn _strdup(v: i32) -> i32 {
    return v;
}

fn foobar() -> i32 {
    return foo__bar();
}

fn cunf() -> _reserved {
    var r: _reserved = _reserved { a: 1 };
    return r;
}

fn func(r: _preserved_fn) -> i32 {
    return r.a;
}

fn foot(v: i32) -> i32 {
    return v;
}

fn ok_fn() -> i32 {
    var n: i32 = _bar(3);
    var m: i32 = _strdup(4);
    if (n != 3) {
        return 1;
    }
    return m - 3;
}

fn main() -> i32 { unsafe {
    var bad: i32 = 0;
    io.puts("sysmacro");
    if (is_reserved(0) != 1) {
        bad += 1;
    }
    if (is_reserved(1) != 1) {
        bad += 1;
    }
    if (is_reserved(2) != 1) {
        bad += 1;
    }
    if (is_reserved(3) != 0) {
        bad += 1;
    }
    if (is_reserved(4) != 0) {
        bad += 1;
    }
    if (foo__bar() != 0) {
        bad += 1;
    }
    if (_bar(2) != 2) {
        bad += 1;
    }
    if (_foo(2) != 2) {
        bad += 1;
    }
    var rr: _reserved = cunf();
    if (rr.a != 1) {
        bad += 1;
    }
    var pf: _preserved_fn = _preserved_fn { a: 9 };
    if (func(pf) != 9) {
        bad += 1;
    }
    if (foobar() != 0) {
        bad += 1;
    }
    if (ok_fn() != 1) {
        bad += 1;
    }
    _reserved_loop: while (1 == 1) {
        bad += 0;
        break _reserved_loop;
    }
    if (foot(5) != 5) {
        bad += 1;
    }
    if (__1v != 0) {
        bad += 1;
    }
    var td: _Typedef = _Typedef { _Field: 1, _field: 2 };
    if (td._Field + td._field != 3) {
        bad += 1;
    }
    var bb: __babar = __babar { f: 3 };
    if (bb.f != 3) {
        bad += 1;
    }
    return bad;
} }
