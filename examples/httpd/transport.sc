// transport.sc: transport-neutral connection interface for the HTTP core.
// 100% safe SafeC.
use net = include(std/net.sc);
use rw = include(std/rw.sc);

pub requirement Transport(T: type) {
    fn tr_read(self: mut(T), buf: ^[]u8) -> Result(usize, rw.IoErr);
    fn tr_write(self: mut(T), data: []u8) -> Result(usize, rw.IoErr);
    fn tr_write_str(self: mut(T), s: str) -> Result(void, rw.IoErr);
}

pub fn tcp_tr_read(self: mut(net.TcpStream), buf: ^[]u8) -> Result(usize, rw.IoErr) {
    return self.read(buf);
}

pub fn tcp_tr_write(self: mut(net.TcpStream), data: []u8) -> Result(usize, rw.IoErr) {
    return self.write(data);
}

pub fn tcp_tr_write_str(self: mut(net.TcpStream), s: str) -> Result(void, rw.IoErr) {
    return rw.write_str(^self, s);
}

satisfy Transport(net.TcpStream) {
    const tr_read = tcp_tr_read;
    const tr_write = tcp_tr_write;
    const tr_write_str = tcp_tr_write_str;
}
