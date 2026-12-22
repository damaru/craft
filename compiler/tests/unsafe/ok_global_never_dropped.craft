// dump: drops
// q: Q143 Q75
// Q143: a top-level `var` global holding an owner is never dropped at exit;
// a local owner in a function is still dropped at scope exit.
var G: Option(own(i32)) = Option.None;

fn local_only() -> void {
    const x: own(i32) = box(1);
}

fn main() -> i32 {
    return 0;
}
