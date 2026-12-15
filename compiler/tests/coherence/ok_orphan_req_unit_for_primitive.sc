// q: Q95
// A user requirement may be satisfied for a primitive type in the unit that
// declares the requirement (place 1 of the orphan rule).
requirement Marker(T: type) { }

satisfy Marker(i32) { }
