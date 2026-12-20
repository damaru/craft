pragma(dynamic);

// A small dynamic order-processing demo.
//
// This file demonstrates SafeC's opt-in dynamic layer (spec/dyn.md):
//   * untyped locals and parameters default to Dyn
//   * list[...] and map{...} literals
//   * implicit boxing, indexing, nested writes and dynamic operators
//   * calling a dyn Fn callback created with Dyn.from_fn
//   * gradual typing: an explicit i64 escape hatch stays statically checked
//   * JSON parse/stringify round-trip over Dyn data

include(std/dyn.sc);
include(std/str.sc);

use io = include(std/io.sc);
use json = include(std/json.sc);

fn apply_discount(args: []Dyn) -> Dyn {
    if args.len != 2 { return Dyn.nil(); }
    const amount: Dyn = args[0];
    const percent: Dyn = args[1];
    if percent <= 0 { return amount; }
    return amount - amount * percent / 100;
}

fn main() -> i32 {
    var order = map{
        "customer": "Ada",
        "priority": true,
        "tags": list["new", "vip"],
        "items": list[
            map{ "sku": "A-1", "price": 200, "qty": 2 },
            map{ "sku": "B-2", "price": 50, "qty": 4 },
        ],
        "coupon": map{ "code": "SAFE20", "percent": 20 },
    };

    // Nested dynamic index write and arithmetic.
    order["items"][1]["qty"] = order["items"][1]["qty"] + 1;
    order["status"] = "open";

    // Dynamic iteration and accumulation.
    var subtotal = 0;
    var item_count = 0;
    for item in order["items"] {
        subtotal += item["price"] * item["qty"];
        item_count = item_count + 1;
    }

    // Invoke a dynamically dispatched callback function.
    const discount_fn: Dyn = Dyn.from_fn(apply_discount);
    var total = discount_fn(subtotal, order["coupon"]["percent"]);

    // Explicit static escape hatch: unbox once, then use static SafeC.
    var static_total: i64 = total.as_i64();
    var tax: i64 = static_total * 5 / 100;
    const grand_total: i64 = static_total + tax;

    order["subtotal"] = subtotal;
    order["total"] = total;
    order["tax"] = tax;
    order["grand_total"] = grand_total;
    order["items_count"] = item_count;
    order["paid"] = false;

    // Dynamic truthiness and comparison on the assembled order.
    if !order["priority"] || order["status"] != "open" {
        return 2;
    }

    // Round-trip through JSON.
    const wire: String = json.stringify(order);
    var decoded = json.parse_str(wire.as_str()) or else (e) {
        io.eprintln("failed to parse serialized order");
        return 3;
    };

    if decoded["grand_total"].as_i64() != 546 {
        io.eprintln("unexpected grand total");
        return 4;
    }
    if decoded["items_count"].as_i64() != 2 {
        io.eprintln("unexpected item count");
        return 5;
    }
    if decoded["coupon"]["code"].as_str() != "SAFE20" {
        io.eprintln("unexpected coupon");
        return 6;
    }
    if decoded["paid"] {
        io.eprintln("order should be unpaid");
        return 7;
    }

    io.println("customer: Ada");
    io.println("items: 2");
    io.println("subtotal: 650");
    io.println("discount: 20%");
    io.println("total: 520");
    io.println("tax: 26");
    io.println("grand_total: 546");
    io.println(wire.as_str());
    return 0;
}
