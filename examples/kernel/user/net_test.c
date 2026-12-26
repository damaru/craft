/* Multi-threaded glibc networking test:
 * 1. AF_UNIX socketpair() bidirectional IPC across fork()
 * 2. AF_INET UDP sendto/recvfrom on 127.0.0.1
 * 3. AF_INET TCP HTTP server thread + client thread on 127.0.0.1:8080
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static int g_srv_ready = 0;

static void *http_server_thread(void *arg) {
    (void)arg;
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { printf("FAIL: server socket\n"); exit(1); }
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) != 0) { printf("FAIL: bind\n"); exit(1); }
    if (listen(s, 4) != 0) { printf("FAIL: listen\n"); exit(1); }
    g_srv_ready = 1;

    struct sockaddr_in peer = {0};
    socklen_t plen = sizeof(peer);
    int c = accept(s, (struct sockaddr *)&peer, &plen);
    if (c < 0) { printf("FAIL: accept\n"); exit(1); }

    char req[128] = {0};
    ssize_t n = recv(c, req, sizeof(req) - 1, 0);
    if (n <= 0 || strncmp(req, "GET /hello HTTP/1.1", 19) != 0) {
        printf("FAIL: server recv '%s'\n", req);
        exit(1);
    }
    const char *resp = "HTTP/1.1 200 OK\r\nContent-Length: 17\r\n\r\nhello-craft-http!";
    send(c, resp, strlen(resp), 0);
    close(c);
    close(s);
    return NULL;
}

int main(void) {
    printf("[net] starting AF_UNIX + UDP + TCP HTTP test suite...\n");
    fflush(stdout);

    /* 1. AF_UNIX socketpair across fork */
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0) { printf("FAIL: socketpair\n"); return 1; }
    pid_t pid = fork();
    if (pid == 0) {
        close(sv[0]);
        char buf[32] = {0};
        read(sv[1], buf, sizeof(buf) - 1);
        if (strcmp(buf, "ping-unix") != 0) _exit(2);
        write(sv[1], "pong-unix", 9);
        close(sv[1]);
        _exit(0);
    }
    close(sv[1]);
    write(sv[0], "ping-unix", 9);
    char ubuf[32] = {0};
    read(sv[0], ubuf, sizeof(ubuf) - 1);
    close(sv[0]);
    int wst = 0;
    waitpid(pid, &wst, 0);
    if (strcmp(ubuf, "pong-unix") != 0 || !WIFEXITED(wst) || WEXITSTATUS(wst) != 0) {
        printf("FAIL: AF_UNIX got '%s'\n", ubuf);
        return 1;
    }
    printf("[net] PASS 1: AF_UNIX socketpair bidirectional IPC\n");

    /* 2. AF_INET UDP sendto / recvfrom */
    int u_srv = socket(AF_INET, SOCK_DGRAM, 0);
    int u_cli = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in uaddr = {0};
    uaddr.sin_family = AF_INET;
    uaddr.sin_port = htons(9001);
    uaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(u_srv, (struct sockaddr *)&uaddr, sizeof(uaddr)) != 0) { printf("FAIL: udp bind\n"); return 1; }
    const char *umsg = "hello-udp-craft";
    sendto(u_cli, umsg, strlen(umsg), 0, (struct sockaddr *)&uaddr, sizeof(uaddr));
    char uin[64] = {0};
    struct sockaddr_in from = {0};
    socklen_t flen = sizeof(from);
    ssize_t un = recvfrom(u_srv, uin, sizeof(uin) - 1, 0, (struct sockaddr *)&from, &flen);
    close(u_cli);
    close(u_srv);
    if (un != (ssize_t)strlen(umsg) || strcmp(uin, umsg) != 0) {
        printf("FAIL: UDP recv '%s'\n", uin);
        return 1;
    }
    printf("[net] PASS 2: AF_INET UDP sendto/recvfrom on 127.0.0.1:9001\n");

    /* 3. Multi-threaded AF_INET TCP HTTP server + client on 127.0.0.1:8080 */
    pthread_t srv_t;
    if (pthread_create(&srv_t, NULL, http_server_thread, NULL) != 0) { printf("FAIL: pthread\n"); return 1; }
    while (!g_srv_ready) sched_yield();

    int cli = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in saddr = {0};
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(8080);
    saddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(cli, (struct sockaddr *)&saddr, sizeof(saddr)) != 0) { printf("FAIL: connect\n"); return 1; }
    const char *get = "GET /hello HTTP/1.1\r\nHost: localhost\r\n\r\n";
    send(cli, get, strlen(get), 0);
    char rbuf[128] = {0};
    ssize_t rn = recv(cli, rbuf, sizeof(rbuf) - 1, 0);
    close(cli);
    pthread_join(srv_t, NULL);
    if (rn <= 0 || strstr(rbuf, "hello-craft-http!") == NULL) {
        printf("FAIL: HTTP response '%s'\n", rbuf);
        return 1;
    }
    printf("[net] PASS 3: AF_INET TCP HTTP server/client on 127.0.0.1:8080\n");
    printf("ALL_NET_TESTS_PASSED\n");
    return 0;
}
