// ISS-146: the declaring unit.  Nothing in the importer constructs an `R`,
// so only using the type as a parameter annotation can make its fields known.
pub struct Inner {
    pub m: i32,
}

pub struct R {
    pub n: i32,
    pub inner: Inner,
}
