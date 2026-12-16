// q: Q95
// ISS-681: `out` is a contextual word in a requirement's parameter list only;
// a requirement may declare trailing output type parameters.
requirement Graph(G: type, out Node: type, out Edge: type) {
    fn neighbors(a: ref(G), n: Node) -> [2]Edge;
}

fn out(out: i32) -> i32 { return out; }
