// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This file MUST be reviewed, audited, and runtime-tested once M6 lands.
//
// Spec:         spec/lib/errobj.md, spec/errors.md §3
// Bindings:     none (Tier 2: allocates via std/str and box)
// Revisit for:  M6 runtime tests; M7 contracts, laws, and theorems.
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
    pub code: i32,
    pub msg: text.String,
    pub at: meta.Location,
    pub cause: Option(own(ErrObj)),
}

pub fn ErrObj.new(code: i32, msg: str, at: meta.Location) -> own(ErrObj) {
    return box(ErrObj {
        code: code,
        msg: text.String.from_str(msg),
        at: at,
        cause: None,
    });
}

pub fn ErrObj.with_cause(code: i32, msg: str, at: meta.Location, cause: own(ErrObj)) -> own(ErrObj) {
    return box(ErrObj {
        code: code,
        msg: text.String.from_str(msg),
        at: at,
        cause: Some(cause),
    });
}

pub fn ErrObj.message(a: lifetime, self: ref(a, ErrObj)) -> str(a) {
    return self.msg.as_str();
}

satisfy error.Error(ErrObj) {
    const message = ErrObj.message;
}

pub fn errobj_fmt(a: lifetime, self: &ErrObj, f: ^fmt.Formatter(a)) -> Result(void, fmt.FmtErr) {
    return f.write_str(self.msg.as_str());
}

satisfy fmt.Format(ErrObj) {
    const format = errobj_fmt;
}

pub fn errobj_from_err(F: type, f: F) -> own(ErrObj) where error.Error(F) {
    const loc: meta.Location = meta.Location { file: "", line: 0, col: 0 };
    return ErrObj.new(0, f.message(), loc);
}

satisfy(F: type) ErrFrom(own(ErrObj), F) where error.Error(F) {
    const from_err = errobj_from_err;
}
