// ISS-681: the `out` parameter of a requirement crosses the .sci boundary
// as the `out` mask, so an importer keeps the functional dependency.
pub requirement Peek(T: type, out Item: type) {
    fn peek(a: ref(T)) -> Item;
}
