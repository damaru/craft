// ffi/h2_nghttp2.sc: safe HTTP/2 server adapter over nghttp2.
//
// SAFETY BOUNDARY: all nghttp2 FFI, raw pointers, callback thunks and unsafe
// blocks live in this module. The safe API (H2Conn) owns the nghttp2 session
// and callback table and frees both in Drop; C buffers are copied into safe
// String/Vec before returning to core. C callbacks receive `user_data` that
// points at the H2State inside the H2Conn currently calling mem_recv/mem_send;
// it is only dereferenced during that call (never retained by nghttp2).
use text = include(std/str.sc);
use vec = include(std/vec.sc);
use reqm = include("http/request.sc");
use resp = include("http/response.sc");
use rtm = include("router.sc");
use u = include("http/util.sc");
use h2 = cinclude("ffi/h2_abi.h");

extern "C" {
    fn sc_slice_from_raw_u8(p: ptr const u8, len: usize) -> []u8;

    fn nghttp2_session_callbacks_new(out: ptr ptr h2.nghttp2_session_callbacks) -> c_int;
    fn nghttp2_session_callbacks_del(cbs: ptr h2.nghttp2_session_callbacks) -> void;
    fn nghttp2_session_server_new(out: ptr ptr h2.nghttp2_session,
                                  cbs: ptr const h2.nghttp2_session_callbacks,
                                  user_data: ptr void) -> c_int;
    fn nghttp2_session_del(s: ptr h2.nghttp2_session) -> void;
    fn nghttp2_session_set_user_data(s: ptr h2.nghttp2_session, user_data: ptr void) -> void;
    fn nghttp2_session_mem_recv2(s: ptr h2.nghttp2_session, data: ptr const u8, len: usize) -> isize;
    fn nghttp2_session_mem_send2(s: ptr h2.nghttp2_session, data: ptr ptr const u8) -> isize;
    fn nghttp2_session_want_read(s: ptr h2.nghttp2_session) -> c_int;
    fn nghttp2_session_want_write(s: ptr h2.nghttp2_session) -> c_int;
    fn nghttp2_session_terminate_session(s: ptr h2.nghttp2_session, error_code: u32) -> c_int;
    fn nghttp2_submit_settings(s: ptr h2.nghttp2_session, flags: u8,
                               iv: ptr const H2Setting, niv: usize) -> c_int;
    fn nghttp2_submit_response2(s: ptr h2.nghttp2_session, stream_id: i32,
                                nva: ptr const H2Nv, nvlen: usize,
                                data_prd: ptr const H2DataProvider) -> c_int;
    fn nghttp2_submit_rst_stream(s: ptr h2.nghttp2_session, flags: u8,
                                 stream_id: i32, error_code: u32) -> c_int;

    fn nghttp2_session_callbacks_set_on_header_callback(
        cbs: ptr h2.nghttp2_session_callbacks,
        cb: (ptr h2.nghttp2_session, ptr const h2.nghttp2_frame, ptr const u8, usize,
             ptr const u8, usize, u8, ptr void) -> c_int) -> void;
    fn nghttp2_session_callbacks_set_on_data_chunk_recv_callback(
        cbs: ptr h2.nghttp2_session_callbacks,
        cb: (ptr h2.nghttp2_session, u8, i32, ptr const u8, usize, ptr void) -> c_int) -> void;
    fn nghttp2_session_callbacks_set_on_frame_recv_callback(
        cbs: ptr h2.nghttp2_session_callbacks,
        cb: (ptr h2.nghttp2_session, ptr const h2.nghttp2_frame, ptr void) -> c_int) -> void;
    fn nghttp2_session_callbacks_set_on_stream_close_callback(
        cbs: ptr h2.nghttp2_session_callbacks,
        cb: (ptr h2.nghttp2_session, i32, u32, ptr void) -> c_int) -> void;
}

pub struct H2Nv {
    pub name: ptr u8,
    pub value: ptr u8,
    pub namelen: usize,
    pub valuelen: usize,
    pub flags: u8,
}

pub struct H2Setting {
    pub settings_id: i32,
    pub value: u32,
}

pub struct H2DataProvider {
    pub source_ptr: ptr void,
    pub read_cb: (ptr void, i32, ptr u8, usize, ptr u32, ptr void, ptr void) -> isize,
}

pub struct H2FrameHd {
    pub length: usize,
    pub stream_id: i32,
    pub type_: u8,
    pub flags: u8,
    pub reserved: u8,
}

pub enum H2ErrKind {
    Config,
    Protocol,
    Limit,
    Io,
}

pub struct H2Err {
    pub kind: H2ErrKind,
    pub code: i32,
}

pub fn H2Err.message(self: &H2Err) -> str(static) {
    match self.kind {
        H2ErrKind.Config   => { return "HTTP/2 configuration failed"; }
        H2ErrKind.Protocol => { return "HTTP/2 protocol error"; }
        H2ErrKind.Limit    => { return "HTTP/2 limit exceeded"; }
        H2ErrKind.Io       => { return "HTTP/2 i/o error"; }
    }
}

pub struct H2Stream {
    pub stream_id: i32,
    pub method: text.String,
    pub target: text.String,
    pub headers: vec.Vec(reqm.Header),
    pub body: text.String,
    pub header_bytes: usize,
    pub end_stream: bool,
    pub dispatched: bool,
    pub closed: bool,
    pub resp_status: u16,
    pub resp_headers: vec.Vec(reqm.Header),
    pub resp_body: text.String,
    pub sent_offset: usize,
    pub response_submitted: bool,
}

fn new_stream(sid: i32) -> H2Stream {
    return H2Stream {
        stream_id: sid,
        method: text.String.new(),
        target: text.String.new(),
        headers: vec.Vec.new(),
        body: text.String.new(),
        header_bytes: 0,
        end_stream: false,
        dispatched: false,
        closed: false,
        resp_status: 200,
        resp_headers: vec.Vec.new(),
        resp_body: text.String.new(),
        sent_offset: 0,
        response_submitted: false,
    };
}

pub struct H2State {
    pub streams: vec.Vec(H2Stream),
    pub active: usize,
    pub max_streams: usize,
    pub max_headers: usize,
    pub max_header_bytes: usize,
    pub max_body: usize,
    pub failed: bool,
    pub fail_code: i32,
}

fn state_find(st: ^H2State, sid: i32) -> usize {
    var i: usize = 0;
    while i < st.streams.len() {
        if st.streams.get_ref(i).stream_id == sid { return i; }
        i = i + 1;
    }
    return st.streams.len();
}

fn state_get_or_add(st: ^H2State, sid: i32) -> usize {
    const idx: usize = state_find(st, sid);
    if idx < st.streams.len() { return idx; }
    if st.active >= st.max_streams {
        st.failed = true;
        st.fail_code = 1;
        return st.streams.len();
    }
    st.streams.push(new_stream(sid));
    st.active = st.active + 1;
    return st.streams.len() - 1;
}

pub extern "C" fn httpd_h2_on_header(
    session: ptr h2.nghttp2_session, frame: ptr const h2.nghttp2_frame,
    name: ptr const u8, namelen: usize, value: ptr const u8, valuelen: usize,
    flags: u8, user_data: ptr void) -> c_int {
    const _ = session;
    const _ = flags;
    if user_data == null { return 0; }
    unsafe {
        const st: ptr H2State = user_data as ptr H2State;
        const fh: ptr const H2FrameHd = frame as ptr const H2FrameHd;
        const sid: i32 = (*fh).stream_id;
        const idx: usize = state_get_or_add(^(*st), sid);
        if idx >= (*st).streams.len() { return 0; }
        const ns: []u8 = sc_slice_from_raw_u8(name, namelen);
        const vs: []u8 = sc_slice_from_raw_u8(value, valuelen);
        const nstr: text.String = text.String.from_bytes(ns);
        const vstr: text.String = text.String.from_bytes(vs);
        const sref: mut(H2Stream) = (*st).streams.get_mut(idx);
        sref.header_bytes = sref.header_bytes + namelen + valuelen;
        if sref.header_bytes > (*st).max_header_bytes
           || sref.headers.len() >= (*st).max_headers {
            (*st).failed = true;
            (*st).fail_code = 2;
            return 0;
        }
        if nstr.as_str() == ":method" {
            sref.method = vstr;
        } else if nstr.as_str() == ":path" {
            sref.target = vstr;
        } else if nstr.as_str() == ":scheme" || nstr.as_str() == ":authority" {
            sref.headers.push(reqm.Header { name: nstr, value: vstr });
        } else {
            sref.headers.push(reqm.Header { name: nstr, value: vstr });
        }
        return 0;
    }
}

pub extern "C" fn httpd_h2_on_data(
    session: ptr h2.nghttp2_session, flags: u8, stream_id: i32,
    data: ptr const u8, len: usize, user_data: ptr void) -> c_int {
    const _ = session;
    const _ = flags;
    if user_data == null { return 0; }
    unsafe {
        const st: ptr H2State = user_data as ptr H2State;
        const idx: usize = state_find(^(*st), stream_id);
        if idx >= (*st).streams.len() { return 0; }
        const sref: mut(H2Stream) = (*st).streams.get_mut(idx);
        if sref.body.len() + len > (*st).max_body {
            (*st).failed = true;
            (*st).fail_code = 3;
            return 0;
        }
        const sl: []u8 = sc_slice_from_raw_u8(data, len);
        const part: text.String = text.String.from_bytes(sl);
        sref.body.push_str(part.as_str());
        return 0;
    }
}

pub extern "C" fn httpd_h2_on_frame_recv(
    session: ptr h2.nghttp2_session, frame: ptr const h2.nghttp2_frame,
    user_data: ptr void) -> c_int {
    const _ = session;
    if user_data == null { return 0; }
    unsafe {
        const st: ptr H2State = user_data as ptr H2State;
        const fh: ptr const H2FrameHd = frame as ptr const H2FrameHd;
        const sid: i32 = (*fh).stream_id;
        const fl: u8 = (*fh).flags;
        if sid > 0 && (fl & 1) != 0 {
            const idx: usize = state_find(^(*st), sid);
            if idx < (*st).streams.len() {
                const sref: mut(H2Stream) = (*st).streams.get_mut(idx);
                sref.end_stream = true;
            }
        }
        return 0;
    }
}

pub extern "C" fn httpd_h2_on_stream_close(
    session: ptr h2.nghttp2_session, stream_id: i32, error_code: u32,
    user_data: ptr void) -> c_int {
    const _ = session;
    const _ = error_code;
    if user_data == null { return 0; }
    unsafe {
        const st: ptr H2State = user_data as ptr H2State;
        const idx: usize = state_find(^(*st), stream_id);
        if idx < (*st).streams.len() {
            const sref: mut(H2Stream) = (*st).streams.get_mut(idx);
            if !sref.closed {
                sref.closed = true;
                if (*st).active > 0 { (*st).active = (*st).active - 1; }
            }
        }
        return 0;
    }
}

pub extern "C" fn httpd_h2_read_cb(
    session: ptr void, stream_id: i32, buf: ptr u8, length: usize,
    data_flags: ptr u32, source: ptr void, user_data: ptr void) -> isize {
    const _ = session;
    const _ = source;
    if user_data == null { return 0; }
    unsafe {
        const st: ptr H2State = user_data as ptr H2State;
        const idx: usize = state_find(^(*st), stream_id);
        if idx >= (*st).streams.len() { return 0; }
        const sref: mut(H2Stream) = (*st).streams.get_mut(idx);
        const total: usize = sref.resp_body.len();
        const off: usize = sref.sent_offset;
        if off >= total {
            *data_flags = *data_flags | 1;
            return 0;
        }
        var n: usize = total - off;
        if n > length { n = length; }
        const b: []u8 = sref.resp_body.as_bytes();
        var i: usize = 0;
        while i < n {
            buf[i] = b[off + i];
            i = i + 1;
        }
        sref.sent_offset = off + n;
        if off + n >= total {
            *data_flags = *data_flags | 1;
        }
        return n as isize;
    }
}

pub struct H2Conn {
    session: ptr void,
    callbacks: ptr void,
    state: H2State,
    provider: H2DataProvider,
}

pub fn H2Conn.new(max_streams: usize, max_headers: usize, max_header_bytes: usize, max_body: usize) -> Result(H2Conn, H2Err) {
    var cbs: ptr h2.nghttp2_session_callbacks = null;
    unsafe {
        if nghttp2_session_callbacks_new(^cbs as ptr ptr h2.nghttp2_session_callbacks) != 0 {
            return Err(H2Err { kind: H2ErrKind.Config, code: 0 });
        }
        nghttp2_session_callbacks_set_on_header_callback(cbs, httpd_h2_on_header);
        nghttp2_session_callbacks_set_on_data_chunk_recv_callback(cbs, httpd_h2_on_data);
        nghttp2_session_callbacks_set_on_frame_recv_callback(cbs, httpd_h2_on_frame_recv);
        nghttp2_session_callbacks_set_on_stream_close_callback(cbs, httpd_h2_on_stream_close);
    }
    var session: ptr h2.nghttp2_session = null;
    unsafe {
        if nghttp2_session_server_new(^session as ptr ptr h2.nghttp2_session, cbs, null) != 0 {
            nghttp2_session_callbacks_del(cbs);
            return Err(H2Err { kind: H2ErrKind.Config, code: 0 });
        }
    }
    var settings: [1]H2Setting;
    settings[0].settings_id = 3; // NGHTTP2_SETTINGS_MAX_CONCURRENT_STREAMS
    settings[0].value = max_streams as u32;
    unsafe {
        const rc: c_int = nghttp2_submit_settings(session, 0, ^settings[0] as ptr const H2Setting, 1);
        if rc != 0 {
            nghttp2_session_del(session);
            nghttp2_session_callbacks_del(cbs);
            return Err(H2Err { kind: H2ErrKind.Config, code: rc as i32 });
        }
    }
    const prov: H2DataProvider = H2DataProvider { source_ptr: null, read_cb: httpd_h2_read_cb };
    const sess_v: ptr void = unsafe { session as ptr void };
    const cbs_v: ptr void = unsafe { cbs as ptr void };
    return Ok(H2Conn {
        session: sess_v,
        callbacks: cbs_v,
        state: H2State {
            streams: vec.Vec.new(),
            active: 0,
            max_streams: max_streams,
            max_headers: max_headers,
            max_header_bytes: max_header_bytes,
            max_body: max_body,
            failed: false,
            fail_code: 0,
        },
        provider: prov,
    });
}

pub fn H2Conn.feed(self: ^H2Conn, data: []u8) -> Result(void, H2Err) {
    var consumed: isize = 0;
    unsafe {
        const s: ptr h2.nghttp2_session = self.session as ptr h2.nghttp2_session;
        nghttp2_session_set_user_data(s, ^self.state as ptr void);
        consumed = nghttp2_session_mem_recv2(s, raw_ptr(data), data.len);
    }
    if consumed < 0 {
        return Err(H2Err { kind: H2ErrKind.Protocol, code: consumed as i32 });
    }
    if self.state.failed {
        return Err(H2Err { kind: H2ErrKind.Limit, code: self.state.fail_code });
    }
    return Ok();
}

pub fn H2Conn.drain(self: ^H2Conn, out: ^text.String) -> Result(void, H2Err) {
    var guard: usize = 0;
    while guard < 1000 {
        guard = guard + 1;
        var data_ptr: ptr const u8 = null;
        var n: isize = 0;
        unsafe {
            const s: ptr h2.nghttp2_session = self.session as ptr h2.nghttp2_session;
            nghttp2_session_set_user_data(s, ^self.state as ptr void);
            n = nghttp2_session_mem_send2(s, ^data_ptr as ptr ptr const u8);
        }
        if n < 0 {
            return Err(H2Err { kind: H2ErrKind.Protocol, code: n as i32 });
        }
        if n == 0 { break; }
        if data_ptr != null {
            const sl: []u8 = unsafe { sc_slice_from_raw_u8(data_ptr, n as usize) };
            u.copy_bytes(out, sl);
        }
    }
    return Ok();
}

fn status_string(code: u16) -> text.String {
    var s: text.String = text.String.new();
    u.append_u64(^s, code as u64);
    return s;
}

pub fn H2Conn.dispatch_ready(self: ^H2Conn, router: &rtm.SharedRouter) -> void {
    var i: usize = 0;
    while i < self.state.streams.len() {
        const done: bool = self.state.streams.get_ref(i).end_stream;
        const dispatched: bool = self.state.streams.get_ref(i).dispatched;
        const closed: bool = self.state.streams.get_ref(i).closed;
        if done && !dispatched && !closed {
            const sref: mut(H2Stream) = self.state.streams.get_mut(i);
            const sid: i32 = sref.stream_id;
            var req: reqm.Request = reqm.request_from_parts(
                sref.method.as_str(), sref.target.as_str(),
                move_headers(^sref.headers), move_string(^sref.body), "");
            var r: resp.Response = match router.dispatch_read(&req) {
                Ok(v) => { v }
                Err(e) => {
                    var er: resp.Response = resp.Response.text(e.status(), e.explain());
                    if e.kind == rtm.DispatchErrKind.MethodNotAllowed {
                        er.set_header("Allow", e.allow.as_str());
                    }
                    er
                }
            };
            sref.dispatched = true;
            sref.resp_status = r.status;
            sref.resp_headers = move_headers(^r.headers);
            sref.resp_body = move_string(^r.body);
            const sess_v: ptr void = self.session;
            const prov_v: ptr const H2DataProvider = unsafe { ^self.provider as ptr const H2DataProvider };
            submit_stream(sess_v, prov_v, sid, ^sref);
        }
        i = i + 1;
    }
}

fn move_headers(src: ^vec.Vec(reqm.Header)) -> vec.Vec(reqm.Header) {
    var dst: vec.Vec(reqm.Header) = vec.Vec.new();
    var i: usize = 0;
    while i < src.len() {
        const h: &reqm.Header = src.get_ref(i);
        dst.push(reqm.Header {
            name: text.String.from_str(h.name.as_str()),
            value: text.String.from_str(h.value.as_str()),
        });
        i = i + 1;
    }
    src.clear();
    return dst;
}

fn move_string(src: ^text.String) -> text.String {
    var dst: text.String = text.String.new();
    dst.push_str(src.as_str());
    src.clear();
    return dst;
}

fn submit_stream(session: ptr void, provider: ptr const H2DataProvider, sid: i32, sref: mut(H2Stream)) -> void {
    const MAX_NVA: usize = 64;
    var nva: [64]H2Nv;
    var count: usize = 0;
    const status_name: str = ":status";
    const status_s: text.String = status_string(sref.resp_status);
    const status_v: str = status_s.as_str();
    unsafe {
        nva[0] = H2Nv {
            name: raw_ptr(status_name) as ptr u8,
            value: raw_ptr(status_v) as ptr u8,
            namelen: status_name.len,
            valuelen: status_v.len,
            flags: 0,
        };
    }
    count = 1;
    var i: usize = 0;
    while i < sref.resp_headers.len() && count < MAX_NVA {
        const h: &reqm.Header = sref.resp_headers.get_ref(i);
        const nm: str = h.name.as_str();
        const vl: str = h.value.as_str();
        unsafe {
            nva[count] = H2Nv {
                name: raw_ptr(nm) as ptr u8,
                value: raw_ptr(vl) as ptr u8,
                namelen: nm.len,
                valuelen: vl.len,
                flags: 0,
            };
        }
        count = count + 1;
        i = i + 1;
    }
    const has_body: bool = sref.resp_body.len() > 0;
    var rc: c_int = 0;
    unsafe {
        const s: ptr h2.nghttp2_session = session as ptr h2.nghttp2_session;
        if has_body {
            rc = nghttp2_submit_response2(s, sid, ^nva[0] as ptr const H2Nv, count,
                                          provider);
        } else {
            rc = nghttp2_submit_response2(s, sid, ^nva[0] as ptr const H2Nv, count,
                                          0 as ptr const H2DataProvider);
        }
    }
    sref.response_submitted = rc == 0;
}

pub fn H2Conn.want_read(self: &H2Conn) -> bool {
    var r: c_int = 0;
    unsafe {
        r = nghttp2_session_want_read(self.session as ptr h2.nghttp2_session);
    }
    return r != 0;
}

pub fn H2Conn.want_write(self: &H2Conn) -> bool {
    var r: c_int = 0;
    unsafe {
        r = nghttp2_session_want_write(self.session as ptr h2.nghttp2_session);
    }
    return r != 0;
}

pub fn H2Conn.close_goaway(self: ^H2Conn) -> void {
    unsafe {
        const _ = nghttp2_session_terminate_session(self.session as ptr h2.nghttp2_session, 0);
    }
}

pub fn h2_conn_drop(self: ^H2Conn) -> void {
    if self.session != null {
        unsafe { nghttp2_session_del(self.session as ptr h2.nghttp2_session); }
        self.session = null;
    }
    if self.callbacks != null {
        unsafe { nghttp2_session_callbacks_del(self.callbacks as ptr h2.nghttp2_session_callbacks); }
        self.callbacks = null;
    }
    // Overwrite the stream Vec so its elements and buffer are dropped even if
    // field drop glue does not run after a custom Drop (see PORTING-REPORT).
    self.state.streams = vec.Vec.new();
}

satisfy Drop(H2Conn) { const drop = h2_conn_drop; }
