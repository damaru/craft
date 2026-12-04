include("std/io.sc");
include("std/http.sc");
include("std/json.sc");

fn rpc_call(url: str, id: i64, method: str, params: Dyn) -> Dyn {
    const req = json({
        "jsonrpc": "2.0",
        "id": id,
        "method": method,
        "params": params
    });
    const body = json.stringify(req);
    const resp = http.post(url, "application/json", body);
    return json.parse(resp);
}

fn main() -> i32 {
    const raw = io.read_file("config.json");
    var cfg = json.parse(raw);

    const url = cfg[Dyn.from("endpoint")].as_str();
    const n = cfg[Dyn.from("retries")].as_i64();

    cfg[Dyn.from("retries")] = Dyn.from(n + 1);
    io.write_file("config.json", json.stringify(cfg));

    const params = json({
        "host": cfg[Dyn.from("host")],
        "retries": n + 1
    });

    const res = rpc_call(url, 1, "status.ping", params);

    match res[Dyn.from("error")].is_null() {
        true => {
            const ok = res[Dyn.from("result")].as_str();
            io.println(ok);
            return 0;
        }
        false => {
            const err = res[Dyn.from("error")][Dyn.from("message")].as_str();
            io.eprintln(err);
            return 1;
        }
    }
}