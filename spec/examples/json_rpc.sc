pragma(dynamic);

// json_rpc.sc: a JSON-RPC client written as a dynamic file (spec/dyn.md §3, Q101).
// Untyped bindings and parameters are Dyn; list[...] and map{...} are Dyn literals;
// literals in Dyn positions are boxed with Dyn.from. Typed bindings stay static.
// http_client.sc is an example-local module, not part of libsafec:
//   pub fn post(url: str, body: []u8) -> Result(Vec(u8), HttpErr)

use io   = include(std/io.sc);
use json = include(std/json.sc);
use http = include("http_client.sc");

// Errors are turned into None with r.ok() (spec/errors.md §2, Q126), so `?` stays on Option.
fn rpc_call(url: str, id: i64, method: str, params: Dyn) -> Option(Dyn) {
    const req = map{
        "jsonrpc": "2.0",
        "id": id,
        "method": Dyn.str_copy(method),      // borrowed text is copied into the GC heap
        "params": params,
    };
    const body: String = json.stringify(req);
    const resp: Vec(u8) = http.post(url, body.as_bytes()).ok()?;
    return json.parse(resp[..]).ok();
}

fn main() -> i32 {
    const raw: Vec(u8) = io.read_file("config.json") or else (e) {
        io.eprintln("cannot read config.json");
        return 2;
    };
    var cfg = json.parse(raw[..]) or else (e) {
        io.eprintln("config.json is not valid JSON");
        return 2;
    };

    const n: i64 = cfg["retries"].as_i64();
    cfg["retries"] = n + 1;                   // IndexSet on the shared map
    cfg["limits"]["last_retries"] = n;        // nested write: rewritten via a var handle (Q128)
    io.write_file("config.json", json.stringify(cfg).as_bytes()) or else (e) {
        io.eprintln("cannot write config.json");
        return 2;
    };

    const params = map{ "host": cfg["host"], "retries": n + 1, "tags": list["ping", "v1"] };
    const endpoint = cfg["endpoint"];            // a named Dyn handle, not a temporary (Q140, Q196)
    const url: str = endpoint.as_str();          // borrows endpoint; valid while it is reachable

    match rpc_call(url, 1, "status.ping", params) {
        Option.Some(res) => {
            if res["error"].is_null() {
                io.println(res["result"].as_str());
                return 0;
            }
            io.eprintln(res["error"]["message"].as_str());
            return 1;
        }
        Option.None => {
            io.eprintln("rpc failed");
            return 1;
        }
    }
}
