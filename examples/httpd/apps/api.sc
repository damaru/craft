// apps/api.sc: JSON endpoints using std/json and Dyn conversions.
// 100% safe SafeC.
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use json = include(std/json.sc);
include(std/dyn.sc);
include(std/str.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use router = include("router.sc");
use u = include("http/util.sc");

fn api_status(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = req;
    const _ = params;
    return resp.Response.json(200, "{\"status\":\"ok\",\"service\":\"httpd\",\"version\":\"0.1.0\"}");
}

fn api_echo(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = params;
    const body: []u8 = req.body.as_bytes();
    const parsed = json.parse_str(req.body.as_str()) or else (e) {
        const _ = e;
        return resp.Response.json(400, "{\"error\":\"invalid json\"}");
    };
    const out: text.String = json.stringify(parsed);
    return resp.Response.json(200, out.as_str());
}

fn api_sum(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = params;
    const parsed = json.parse_str(req.body.as_str()) or else (e) {
        const _ = e;
        return resp.Response.json(400, "{\"error\":\"invalid json\"}");
    };
    const values_key: Dyn = Dyn.str_copy("values");
    const vals: Dyn = Dyn.get(&parsed, values_key);
    if !vals.is_list() {
        return resp.Response.json(400, "{\"error\":\"values must be a list\"}");
    }
    var sum: i64 = 0;
    var count: i64 = 0;
    const it = Dyn.iter(vals);
    var iter: DynIter = it;
    while true {
        match iter.next() {
            Some(item) => {
                match item.try_as_i64() {
                    Some(v) => { sum = sum + v; count = count + 1; }
                    None => { return resp.Response.json(400, "{\"error\":\"values must be integers\"}"); }
                }
            }
            None => { break; }
        }
    }
    var body: text.String = text.String.from_str("{\"sum\":");
    u.append_i64(^body, sum);
    body.push_str(",\"count\":");
    u.append_i64(^body, count);
    body.push_str("}");
    return resp.Response.json(200, body.as_str());
}

fn api_meta(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = params;
    var map: Dyn = Dyn.map();
    Dyn.set(^map, Dyn.str_copy("method"), Dyn.str_copy(req.method.as_str()));
    Dyn.set(^map, Dyn.str_copy("path"), Dyn.str_copy(req.path.as_str()));
    Dyn.set(^map, Dyn.str_copy("query"), Dyn.str_copy(req.query.as_str()));
    Dyn.set(^map, Dyn.str_copy("target"), Dyn.str_copy(req.target.as_str()));
    const out: text.String = json.stringify(map);
    return resp.Response.json(200, out.as_str());
}

pub fn register(r: ^router.Router) -> Result(void, router.RouteErr) {
    match r.get("/api/status", api_status) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.post("/api/echo", api_echo) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.post("/api/sum", api_sum) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.get("/api/meta", api_meta) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    return Ok();
}
