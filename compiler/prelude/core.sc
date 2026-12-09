// SafeC prelude: the names every unit can use without importing.
// This skeleton declares the well-known names; the full §13.1 table and the
// method sets grow as later milestones add them.

pub enum Option(T: type) {
    Some(T),
    None,
}

pub enum Result(T: type, E: type) {
    Ok(T),
    Err(E),
}

pub requirement Copy(T: type) { }
pub requirement Eq(T: type) where PartialEq(T) { }
pub requirement PartialEq(T: type) { }
pub requirement Ord(T: type) where Eq(T), PartialOrd(T) { }
pub requirement PartialOrd(T: type) where PartialEq(T) { }
pub requirement Iterator(T: type) { }
pub requirement IntoIterator(T: type) { }
pub requirement Hash(T: type) { }
pub requirement Send(T: type) { }
pub requirement Sync(T: type) { }
pub requirement Drop(T: type) { }
