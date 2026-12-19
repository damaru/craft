// expect: E613 line 5
// flags: --embed-max=4
// q: Q66
use meta = include("std/meta.sc");
const DATA: str(static) = meta.embed_str("data.txt");
