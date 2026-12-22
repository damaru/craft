// q: Q95
// ISS-681: two `out` parameters - `Graph(G, out Node, out Edge)` - improve
// both outputs from the input tuple.  The call `degree(g, vtx)` omits every
// type argument: G from `g`, Node from `vtx`, and Edge from Graph's unique
// satisfaction.
requirement Graph(G: type, out Node: type, out Edge: type) {
    fn degree(a: ref(G), n: Node) -> Edge;
}

struct Adj { n: i32 }
struct Vtx { id: i32 }
struct Ed { w: i32 }

fn adj_degree(a: ref(Adj), n: Vtx) -> Ed { return Ed { w: 0 }; }
satisfy Graph(Adj, Vtx, Ed) { const degree = adj_degree; }

fn degree(G: type, N: type, E: type, g: G, n: N) -> E where Graph(G, N, E) {
    return Graph.degree(&g, n);
}

fn main() -> i32 {
    var g: Adj = Adj { n: 0 };
    const e: Ed = degree(g, Vtx { id: 1 });
    return e.w;
}
