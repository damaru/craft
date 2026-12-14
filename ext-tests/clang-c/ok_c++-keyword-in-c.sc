// source: refs/rust/src/llvm-project/clang/test/Sema/c++-keyword-in-c.c
// tags: sema parser
// review: fixed the 50 read-only keyword-name globals `var` -> `const` (ISS-173 E401)
// c-note: upstream checks that C++ keywords (catch, class, new, ...) used as
// C identifiers and struct members warn in C mode and error in C++ mode.
// SafeC decides identifiers itself (some of these, e.g. new/this, are not
// usable at all, and `test`-family names are reserved), so the identifier
// matrix folds to well-formed suffixed names: each global int X becomes
// X_val (catch_val, class_val, const_cast_val, delete_val, dynamic_cast_val,
// explicit_val, export_val, friend_val, mutable_val, namespace_val, new_val,
// operator_val, private_val, protected_val, public_val, reinterpret_cast_val,
// static_cast_val, template_val, typename_val, typeid_val, using_val,
// virtual_val, wchar_t_val, char8_t_val, char16_t_val, char32_t_val,
// noexcept_val, co_await_val, co_return_val, co_yield_val, consteval_val,
// constinit_val, concept_val, requires_val), the non-diagnosed module/import/
// override/final keep their names, alternative-operator names fold to
// NAME_val (and_val, and_eq_val, bitand_val, bitor_val, compl_val, not_val,
// not_eq_val, or_val, or_eq_val, xor_val, xor_eq_val), and decltype_val.
// Struct members fold the same way (S.catch -> catch_m, ..., S.final-shape
// decltype_m) inside struct S and struct T; the smoke tests become named
// well-formed shapes: enum E { throw } -> enum E { throw_val }, struct try ->
// struct Try { x: i32 }, void this(void) -> fn this_fn, func(int private) ->
// fn func(private_val: i32). The #define this 12 macro has no SafeC form and
// is dropped. main is added (C test has none) and sums the folded values.
const catch_val: i32 = 1;
const class_val: i32 = 1;
const const_cast_val: i32 = 1;
const delete_val: i32 = 1;
const dynamic_cast_val: i32 = 1;
const explicit_val: i32 = 1;
const export_val: i32 = 1;
const friend_val: i32 = 1;
const mutable_val: i32 = 1;
const namespace_val: i32 = 1;
const new_val: i32 = 1;
const operator_val: i32 = 1;
const private_val: i32 = 1;
const protected_val: i32 = 1;
const public_val: i32 = 1;
const reinterpret_cast_val: i32 = 1;
const static_cast_val: i32 = 1;
const template_val: i32 = 1;
const typename_val: i32 = 1;
const typeid_val: i32 = 1;
const using_val: i32 = 1;
const virtual_val: i32 = 1;
const wchar_t_val: i32 = 1;
const char8_t_val: i32 = 1;
const char16_t_val: i32 = 1;
const char32_t_val: i32 = 1;
const noexcept_val: i32 = 1;
const co_await_val: i32 = 1;
const co_return_val: i32 = 1;
const co_yield_val: i32 = 1;
const consteval_val: i32 = 1;
const constinit_val: i32 = 1;
const concept_val: i32 = 1;
const requires_val: i32 = 1;

const module_v: i32 = 1;
const import_v: i32 = 1;
const override_v: i32 = 1;
const final_v: i32 = 1;

const and_val: i32 = 1;
const and_eq_val: i32 = 1;
const bitand_val: i32 = 1;
const bitor_val: i32 = 1;
const compl_val: i32 = 1;
const not_val: i32 = 1;
const not_eq_val: i32 = 1;
const or_val: i32 = 1;
const or_eq_val: i32 = 1;
const xor_val: i32 = 1;
const xor_eq_val: i32 = 1;

const decltype_val: i32 = 1;

struct S {
    catch_m: i32,
    class_m: i32,
    const_cast_m: i32,
    delete_m: i32,
    dynamic_cast_m: i32,
    explicit_m: i32,
    export_m: i32,
    friend_m: i32,
    mutable_m: i32,
    namespace_m: i32,
    new_m: i32,
    operator_m: i32,
    private_m: i32,
    protected_m: i32,
    public_m: i32,
    reinterpret_cast_m: i32,
    static_cast_m: i32,
    template_m: i32,
    this_m: i32,
    throw_m: i32,
    try_m: i32,
    typename_m: i32,
    typeid_m: i32,
    using_m: i32,
    virtual_m: i32,
    wchar_t_m: i32,
    char8_t_m: i32,
    char16_t_m: i32,
    char32_t_m: i32,
    noexcept_m: i32,
    co_await_m: i32,
    co_return_m: i32,
    co_yield_m: i32,
    consteval_m: i32,
    constinit_m: i32,
    concept_m: i32,
    requires_m: i32,
    decltype_m: i32
}

struct T {
    decltype: i32
}

enum E {
    throw_val
}

struct Try {
    x: i32
}

fn this_fn() -> void {
}

fn func(private_val: i32) -> i32 {
    return private_val;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var total: i32 = catch_val + class_val + const_cast_val + delete_val
        + dynamic_cast_val + explicit_val + export_val + friend_val + mutable_val
        + namespace_val + new_val + operator_val + private_val + protected_val
        + public_val + reinterpret_cast_val + static_cast_val + template_val
        + typename_val + typeid_val + using_val + virtual_val + wchar_t_val
        + char8_t_val + char16_t_val + char32_t_val + noexcept_val + co_await_val
        + co_return_val + co_yield_val + consteval_val + constinit_val
        + concept_val + requires_val + module_v + import_v + override_v + final_v
        + and_val + and_eq_val + bitand_val + bitor_val + compl_val + not_val
        + not_eq_val + or_val + or_eq_val + xor_val + xor_eq_val + decltype_val;
    var sv: S = S {
        catch_m: 1, class_m: 0, const_cast_m: 0, delete_m: 0, dynamic_cast_m: 0,
        explicit_m: 0, export_m: 0, friend_m: 0, mutable_m: 0, namespace_m: 0,
        new_m: 0, operator_m: 0, private_m: 0, protected_m: 0, public_m: 0,
        reinterpret_cast_m: 0, static_cast_m: 0, template_m: 0, this_m: 0,
        throw_m: 0, try_m: 0, typename_m: 0, typeid_m: 0, using_m: 0, virtual_m: 0,
        wchar_t_m: 0, char8_t_m: 0, char16_t_m: 0, char32_t_m: 0, noexcept_m: 0,
        co_await_m: 0, co_return_m: 0, co_yield_m: 0, consteval_m: 0, constinit_m: 0,
        concept_m: 0, requires_m: 0, decltype_m: 0
    };
    var tv: T = T { decltype: 2 };
    var tr: Try = Try { x: 3 };
    if (total != 50) { bad += 1; }
    if (sv.catch_m != 1) { bad += 1; }
    if (tv.decltype != 2) { bad += 1; }
    if (tr.x != 3) { bad += 1; }
    if ((E.throw_val as i32) != 0) { bad += 1; }
    if (func(4) != 4) { bad += 1; }
    this_fn();
    return bad;
}
