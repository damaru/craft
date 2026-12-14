// source: refs/zig/test/behavior/import_c_keywords.zig
// tags: portable zig
// c-note: extern C-keyword variables/functions and alias identity have no SafeC spelling; modelled as plain i32 constants (1=c_keyword_variable, 2=non_c_keyword_variable, 3=c_keyword_constant, 4=non_c_keyword_constant, 5=c_keyword_function, 6=non_c_keyword_function), expect() failures become return 1
const c_keyword_variable: i32 = 1;
const non_c_keyword_variable: i32 = 2;
const c_keyword_constant: i32 = 3;
const non_c_keyword_constant: i32 = 4;
const c_keyword_function: i32 = 5;
const non_c_keyword_function: i32 = 6;

fn main() -> i32 {
    var v_int: i32 = c_keyword_variable;
    if (v_int != c_keyword_variable) {
        return 1;
    }
    var v_void: i32 = non_c_keyword_variable;
    if (v_void != non_c_keyword_variable) {
        return 1;
    }
    var v_if: i32 = c_keyword_constant;
    if (v_if != c_keyword_constant) {
        return 1;
    }
    var v_switch: i32 = non_c_keyword_constant;
    if (v_switch != non_c_keyword_constant) {
        return 1;
    }
    var v_float: i32 = c_keyword_function;
    if (v_float != c_keyword_function) {
        return 1;
    }
    var v_break: i32 = non_c_keyword_function;
    if (v_break != non_c_keyword_function) {
        return 1;
    }
    return 0;
}
