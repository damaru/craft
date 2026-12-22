// q: Q101
pragma(dynamic);
// dyn.md 3: list[...] and map{...} are literals in a dynamic file; elsewhere they are plain names.
fn demo(id: i64, n: i64) -> i32 {
    const e = list[];
    const l = list["ping", "v1", n + 1,];
    const nested = list[list[1, 2], map{ "k": list[] }];
    const m0 = map{};
    const m = map{ "jsonrpc": "2.0", "id": id, "tags": list["a"], };
    const r = cfg["limits"]["last"];
    if n == 1 { return 1; }
    return 0;
}
