// The requirement and the head type of the wrapped first argument both live
// in this unit.
pub struct Vec(T: type) { x: T }

pub requirement Show(T: type) { }
