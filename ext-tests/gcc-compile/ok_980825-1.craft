// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980825-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 option dropped. The nested include struct
// c-note: becomes a named file-scope struct. The extern Option data
// c-note: becomes a defined var global option_vals (Option would
// c-note: shadow the prelude type). Enum members are qualified. The
// c-note: K&R list parameter is normalised; *p tests and p stepping
// c-note: are inside unsafe with the char widened to i32 codes for
// c-note: the match (char patterns do not unify with c_char). error
// c-note: is renamed error_fn (prelude name collision); clearTagList
// c-note: and error_fn are implicit declarations in C and become
// c-note: extern declarations.
enum boolean {
    FALSE,
    TRUE
}
enum _errorTypes {
    FATAL = 1,
    WARNING = 2,
    PERROR = 4
}
struct include_s {
    classNames: boolean,
    defines: boolean,
    enumerators: boolean
}
struct optionValues {
    include: include_s
}
var option_vals: optionValues = optionValues { include: include_s { classNames: boolean.FALSE, defines: boolean.FALSE, enumerators: boolean.FALSE } };
extern "C" {
    fn clearTagList() -> void;
    fn error_fn(code: _errorTypes, fmt: ptr const c_char, ch: c_char) -> i32;
}
fn applyTagInclusionList(list: ptr const c_char) -> void {
    var mode: boolean = boolean.TRUE;
    var p: ptr const c_char = list;
    while (true) {
        var ch: c_char = 0 as c_char;
        unsafe {
            ch = *p;
        }
        if (ch == (0 as c_char)) {
            break;
        }
        var code: i32 = ch as i32;
        match (code) {
            61 => {
                clearTagList();
                mode = boolean.TRUE;
            }
            43 => {
                mode = boolean.TRUE;
            }
            45 => {
                mode = boolean.FALSE;
            }
            99 => {
                unsafe {
                    option_vals.include.classNames = mode;
                }
            }
            100 => {
                unsafe {
                    option_vals.include.defines = mode;
                }
            }
            101 => {
                unsafe {
                    option_vals.include.enumerators = mode;
                }
            }
            default => {
                var z: i32 = error_fn(_errorTypes.FATAL, "-i: Invalid tag option '%c'", ch);
            }
        }
        unsafe {
            p = p + 1;
        }
    }
}
