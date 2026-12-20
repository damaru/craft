// ============================================================================
// STATUS: RUNTIME-TESTED — verified with `safec check` and `compiler/tests/stdlib/`.
// Spec:         spec/lib/errobj.md, spec/errors.md §3
// Bindings:     none (Tier 2: allocates via std/str and box)
//
// REVISIT-M7-RULES:
//   - Cause-chain acyclicity: guaranteed structurally by `own(ErrObj)` tree
//     ownership (every chain terminates in `None`).
// ============================================================================

use error = include(std/error.sc);
use text = include(std/str.sc);
use fmt = include(std/fmt.sc);
use meta = include(std/meta.sc);

pub struct ErrObj {
    code_v: i64,
    msg_v: text.String,
    at_v: meta.Location,
    cause_v: Option(own(ErrObj)),
}

pub fn ErrObj.new(a: lifetime, code: i64, msg: str(a)) -> own(ErrObj) {
    const loc: meta.Location = meta.Location { file: "", line: 0, col: 0 };
    return ErrObj.new_at(code, msg, loc);
}

pub fn ErrObj.new_at(a: lifetime, code: i64, msg: str(a), at: meta.Location) -> own(ErrObj) {
    return box(ErrObj {
        code_v: code,
        msg_v: text.String.from_str(msg),
        at_v: at,
        cause_v: None,
    });
}

pub comptime fn here(code: expr, msg: expr) -> expr {
    return quote {
        ErrObj.new_at($code, $msg, meta.Location { file: file(), line: line(), col: meta.column() })
    };
}

pub fn ErrObj.with_cause(self: own(ErrObj), c: own(ErrObj)) -> own(ErrObj) {
    var e = self;
    e.cause_v = Some(c);
    return e;
}

pub fn ErrObj.message(a: lifetime, self: ref(a, ErrObj)) -> str(a) {
    return self.msg_v.as_str();
}

satisfy error.Error(ErrObj) {
    const message = ErrObj.message;
}

pub fn errobj_fmt(a: lifetime, self: &ErrObj, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    return f.write_str(self.msg_v.as_str());
}

satisfy fmt.Format(ErrObj) {
    const format = errobj_fmt;
}

pub fn ErrObj.from_error(T: type, e: &T) -> own(ErrObj) where error.Error(T) {
    const loc: meta.Location = meta.Location { file: "", line: 0, col: 0 };
    return ErrObj.new_at(0, e.message(), loc);
}

extern "C" {
    fn strerror(code: c_int) -> ptr u8;
}

pub fn ErrObj.from_errno(code: c_int) -> own(ErrObj) {
    const loc: meta.Location = meta.Location { file: "", line: 0, col: 0 };
    unsafe {
        const p: ptr const u8 = strerror(code) as ptr const u8;
        if p == null {
            return ErrObj.new_at(code as i64, "unknown error", loc);
        }
        const cs: text.CStr(static) = text.CStr.from_ptr(p as ptr const c_char);
        const s: str(static) = cs.as_str();
        return ErrObj.new_at(code as i64, s, loc);
    }
}

pub fn ErrObj.code(self: &ErrObj) -> i64 {
    return self.code_v;
}

pub fn ErrObj.file(self: &ErrObj) -> str(static) {
    return self.at_v.file;
}

pub fn ErrObj.line(self: &ErrObj) -> u32 {
    return self.at_v.line;
}

pub fn ErrObj.cause(a: lifetime, self: ref(a, ErrObj)) -> Option(ref(a, ErrObj)) {
    match &self.cause_v {
        None => { return None; }
        Some(c) => {
            unsafe {
                const pp: ptr const ptr ErrObj = c as ptr const ptr ErrObj;
                const p: ptr ErrObj = *pp;
                return Some(p as ref(a, ErrObj));
            }
        }
    }
}

pub fn errobj_from_err(F: type, f: F) -> own(ErrObj) where error.Error(F) {
    return ErrObj.from_error(&f);
}

satisfy(F: type) ErrFrom(own(ErrObj), F) where error.Error(F) {
    const from_err = errobj_from_err;
}
