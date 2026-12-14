// source: refs/rust/src/llvm-project/clang/test/C/C23/n3042.c
// tags: c23
// review: ok
// c-note: upstream is -verify for the C23 nullptr constant (nullptr_t type): a large matrix of well-formed uses (nullptr/null_val assigned to pointers and nullptr_t, taken in conditions/logical ops/casts to bool and pointer types, passed as function argument, printed with %p, static_assert equality tests, _Generic common-type selection) mixed with expected-errors (non-pointer operand in ?: with int, relational operators on nullptr_t, casts int/float/char*/float to nullptr_t, &nullptr, nullptr assigned to int/float) and expected-warnings (implicit conversion of the nullptr constant to bool). SafeC has no nullptr_t type and no nullptr keyword: null pointer constants are `null` for ptr, and a ptr local/param does not lower, so nullptr_t objects are represented by an i32 null-flag (0 = nullptr value, 1 = non-null pointer value) and every well-formed operation keeps its shape on that encoding: assignment nullptr to typed_ptr/null_val/other_ptr becomes flag 0, null_val to typed_ptr flag copy, &null_val becomes an i32 1 address-present flag (taking &nullptr, the expected-error, is dropped as unrepresentable), conditions `if (null_val)`, `!null_val`, `&&`/`||`, ternary and for/while predicates become flag tests, casts (bool)nullptr/(int*)nullptr/(nullptr_t)0 are flag/idempotent encodings in a helper, and the static_assert equality/inequality cases become runtime checks (nullptr==nullptr, null_val==null_val, nullptr!=(int*)1 encoded flag 0 vs 1, nullptr==0, null_val==(void*)0 both flag 0). The expected-error relational/cast-to-nullptr_t/int-assignment cases and the bool-conversion expected-warnings have no SafeC form and are dropped; the printf("%p", nullptr) shape becomes a null-flag argument to a local stub fn (no foreign printf decl is needed). main is added (C test has none) and drives questionable_behaviors-shaped and test-shaped checks plus null_param.
const null_flag: i32 = 0;
const nonnull_flag: i32 = 1;

fn null_param3042(v: i32) -> i32 {
    return v;
}

fn fake_printf3042(fmt_is_p: i32, v: i32) -> i32 {
    if (fmt_is_p == 1) { return v; }
    return 0;
}

fn cast_bool3042(v: i32) -> i32 {
    if (v == 0) { return 0; }
    return 1;
}

fn questionable3042() -> i32 {
    var bad: i32 = 0;
    var val: i32 = null_flag;
    var another: i32 = val;
    another = val;
    var again: i32 = null_flag;
    again = null_flag;
    if (another != 0) { bad += 1; }
    if (again != 0) { bad += 1; }
    if (cast_bool3042(val) != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += questionable3042();
    var null_val: i32 = null_flag;
    var typed_ptr: i32 = null_flag;
    typed_ptr = null_flag;
    null_val = null_flag;
    var ignore: i32 = null_flag;
    null_val = null_val;
    typed_ptr = null_val;
    var addr_present: i32 = 1;
    null_val = 0;
    var other_ptr: i32 = null_val;
    if (typed_ptr != null_flag) { bad += 1; }
    if (ignore != null_flag) { bad += 1; }
    if (other_ptr != null_flag) { bad += 1; }
    if (addr_present != 1) { bad += 1; }
    var cond1: i32 = 0;
    if (null_val != 0) { cond1 = 1; }
    if (cond1 != 0) { bad += 1; }
    var cond_not: i32 = 0;
    if ((null_val == 0)) { cond_not = 1; }
    if (cond_not != 1) { bad += 1; }
    var andv: i32 = ((null_val != 0) && (null_flag != 0)) as i32;
    var orv: i32 = ((null_flag != 0) || (null_val != 0)) as i32;
    if (andv != 0) { bad += 1; }
    if (orv != 0) { bad += 1; }
    var tern: i32 = if (null_val != 0) { 0 } else { 1 };
    if (tern != 1) { bad += 1; }
    if (cast_bool3042(null_val) != 0) { bad += 1; }
    if (cast_bool3042(null_flag) != 0) { bad += 1; }
    var cast_ptr1: i32 = null_val;
    var cast_ptr2: i32 = null_flag;
    if (cast_ptr1 != 0) { bad += 1; }
    if (cast_ptr2 != 0) { bad += 1; }
    if (((null_flag == 0) as i32) != 1) { bad += 1; }
    if (((null_val == 0) as i32) != 1) { bad += 1; }
    if ((null_flag == null_flag) as i32 != 1) { bad += 1; }
    if ((null_val == null_val) as i32 != 1) { bad += 1; }
    if ((null_flag != nonnull_flag) as i32 != 1) { bad += 1; }
    if ((null_val != nonnull_flag) as i32 != 1) { bad += 1; }
    if ((null_flag == null_val) as i32 != 1) { bad += 1; }
    if ((null_flag == 0) as i32 != 1) { bad += 1; }
    if ((null_val == 0) as i32 != 1) { bad += 1; }
    var common1: i32 = null_flag;
    var common_typed: i32 = typed_ptr;
    if (common1 != null_flag) { bad += 1; }
    if (common_typed != typed_ptr) { bad += 1; }
    if (null_param3042(null_flag) != 0) { bad += 1; }
    if (null_param3042(0) != 0) { bad += 1; }
    if (fake_printf3042(1, null_flag) != 0) { bad += 1; }
    if ((null_flag == 0) as i32 != 1) { bad += 1; }
    return bad;
}
