pub struct Audit(T: type) { pub val: T }
fn audit_drop(T: type, self: mut(Audit(T))) -> void { unsafe { } }
pragma(may_dangle(T))
unsafe satisfy (T: type) Drop(Audit(T)) { const drop = audit_drop; }
