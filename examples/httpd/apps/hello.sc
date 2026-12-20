// apps/hello.sc: static typed routes demonstrating the Handler API.
// 100% safe SafeC.
use text = include(std/str.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use router = include("router.sc");
use u = include("http/util.sc");

fn root(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = req;
    const _ = params;
    return resp.Response.text(200, "hello from safec httpd\n");
}

fn hello(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = req;
    const _ = params;
    return resp.Response.json(200, "{\"message\":\"hello\",\"app\":\"hello\"}");
}

fn greet(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = req;
    var name: str = "world";
    match params.find("name") {
        Some(v) => { name = v; }
        None => { }
    }
    var body: text.String = text.String.from_str("{\"message\":\"hello, ");
    body.push_str(name);
    body.push_str("\"}");
    return resp.Response.json(200, body.as_str());
}


fn query_u64(query: str, name: str) -> u64 {
    var pos0: usize = 0;
    var i: usize = 0;
    while i <= query.len {
        if i == query.len || query[i] == 38 {
            const part: str = query[pos0..i];
            var eq: usize = part.len;
            var k: usize = 0;
            while k < part.len {
                if part[k] == 61 { eq = k; break; }
                k = k + 1;
            }
            if eq < part.len && part[0..eq] == name {
                match u.parse_u64(part[eq + 1..part.len]) {
                    Some(v) => { return v; }
                    None => { return 0; }
                }
            }
            pos0 = i + 1;
        }
        i = i + 1;
    }
    return 0;
}

fn slow(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = params;
    const ms: u64 = query_u64(req.query.as_str(), "ms");
    if ms == 0 {
        return resp.Response.text(200, "slow\n");
    }
    const bounded: u64 = if ms > 60000 { 60000 } else { ms };
    match sleep(bounded) {
        Ok(_) => { return resp.Response.text(200, "slow\n"); }
        Err(_) => { return resp.Response.text(504, "request timed out\n"); }
    }
}


fn chunked(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = req; const _ = params;
    var r: resp.Response = resp.Response.text(200, "chunk-one;chunk-two;chunk-three");
    r.chunked = true;
    return r;
}

fn echo(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = params;
    var r: resp.Response = resp.Response.new(200);
    r.set_body(req.body.as_str());
    r.set_header("Content-Type", "application/octet-stream");
    return r;
}

fn fail(req: &reqm.Request, params: &router.Params) -> resp.Response {
    const _ = req; const _ = params;
    return resp.Response.text(500, "internal error demo\n");
}

pub fn register(r: ^router.Router) -> Result(void, router.RouteErr) {
    match r.get("/", root) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.get("/hello", hello) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.get("/hello/:name", greet) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.get("/slow", slow) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.get("/chunked", chunked) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.post("/echo", echo) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    match r.get("/error", fail) {
        Err(e) => { return Err(e); }
        Ok(_) => { }
    }
    return Ok();
}
