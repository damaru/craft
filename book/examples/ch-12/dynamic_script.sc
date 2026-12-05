pragma(dynamic);

use io = include(std/io.sc);
use json = include(std/json.sc);
include(std/dyn.sc);
include(std/str.sc);

fn bonus(item, extra) {
    return item["score"] + extra;
}

fn main() -> i32 {
    const items = list[
        map{ "name": "a", "score": 10 },
        map{ "name": "b", "score": 25 },
    ];
    var total: i64 = 0;
    for item in items {
        total += bonus(item, 5).as_i64();
    }
    const summary = map{ "total": total, "ok": true };
    io.println(json.stringify(summary).as_str());
    return 0;
}