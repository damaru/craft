// dump: ast
// theorem inside requirement and satisfy desugars to the canonical law
// member and satisfaction law line (ISS-219).
requirement Ord(T: type) {
    theorem irreflexive(a: ref(T)) -> holds(!lt(a, a));
}

satisfy Ord(u8) {
    theorem irreflexive by test(all());
}

fn main() -> i32 { return 0; }
