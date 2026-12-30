#define _GNU_SOURCE
#include <arpa/inet.h>
#include <dlfcn.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static uint32_t vpn_addr;
static int debug_enabled;
static int (*real_bind)(int, const struct sockaddr *, socklen_t);
static int (*real_connect)(int, const struct sockaddr *, socklen_t);
static int (*real_socket)(int, int, int);
static int (*real_getaddrinfo)(const char *, const char *,
                               const struct addrinfo *, struct addrinfo **);
static ssize_t (*real_sendto)(int, const void *, size_t, int,
                              const struct sockaddr *, socklen_t);
static ssize_t (*real_sendmsg)(int, const struct msghdr *, int);
static int (*real_sendmmsg)(int, struct mmsghdr *, unsigned int, int);

__attribute__((constructor)) static void shim_init(void) {
    const char *ip = getenv("NIGHTCAP_VPN_BIND_IP");
    if (ip != NULL && ip[0] != '\0') {
        inet_pton(AF_INET, ip, &vpn_addr);
    }
    const char *dbg = getenv("NIGHTCAP_VPN_SHIM_DEBUG");
    if (dbg != NULL && dbg[0] == '1') {
        debug_enabled = 1;
    }
    real_bind = dlsym(RTLD_NEXT, "bind");
    real_connect = dlsym(RTLD_NEXT, "connect");
    real_socket = dlsym(RTLD_NEXT, "socket");
    real_getaddrinfo = dlsym(RTLD_NEXT, "getaddrinfo");
    real_sendto = dlsym(RTLD_NEXT, "sendto");
    real_sendmsg = dlsym(RTLD_NEXT, "sendmsg");
    real_sendmmsg = dlsym(RTLD_NEXT, "sendmmsg");
}

static int is_loopback(uint32_t addr) {
    return (ntohl(addr) >> 24) == 127;
}

static int needs_vpn(const struct sockaddr *addr, socklen_t len) {
    if (vpn_addr == 0 || addr == NULL || len < sizeof(struct sockaddr_in) ||
        addr->sa_family != AF_INET) {
        return 0;
    }
    const struct sockaddr_in *in = (const struct sockaddr_in *)addr;
    if (in->sin_addr.s_addr == htonl(INADDR_ANY) ||
        in->sin_addr.s_addr == htonl(INADDR_BROADCAST) ||
        is_loopback(in->sin_addr.s_addr)) {
        return 0;
    }
    if (ntohs(in->sin_port) == 53) {
        return 0;
    }
    return 1;
}

static void ensure_bound(int fd) {
    struct sockaddr_in local;
    socklen_t local_len = sizeof(local);
    memset(&local, 0, sizeof(local));
    if (getsockname(fd, (struct sockaddr *)&local, &local_len) != 0) {
        return;
    }
    if (local.sin_family != AF_INET) {
        return;
    }
    if (local.sin_port != 0) {
        return;
    }
    struct sockaddr_in bind_sa;
    memset(&bind_sa, 0, sizeof(bind_sa));
    bind_sa.sin_family = AF_INET;
    bind_sa.sin_addr.s_addr = vpn_addr;
    bind_sa.sin_port = 0;
    int rc = real_bind(fd, (const struct sockaddr *)&bind_sa, sizeof(bind_sa));
    if (debug_enabled) {
        fprintf(stderr, "nightcap-vpn-shim: bind fd=%d rc=%d errno=%d\n",
                fd, rc, rc == 0 ? 0 : errno);
    }
}

int bind(int fd, const struct sockaddr *addr, socklen_t len) {
    if (vpn_addr != 0 && addr != NULL && len >= sizeof(struct sockaddr_in) &&
        addr->sa_family == AF_INET) {
        struct sockaddr_in copy;
        memcpy(&copy, addr, sizeof(copy));
        if (copy.sin_addr.s_addr == htonl(INADDR_ANY)) {
            /* Rewrite client ephemeral binds, but leave listening servers
             * bound to 0.0.0.0 so local and LAN access keeps working. */
            if (copy.sin_port == 0) {
                copy.sin_addr.s_addr = vpn_addr;
                return real_bind(fd, (const struct sockaddr *)&copy, sizeof(copy));
            }
            return real_bind(fd, addr, len);
        }
        if (copy.sin_addr.s_addr != htonl(INADDR_BROADCAST) &&
            !is_loopback(copy.sin_addr.s_addr)) {
            copy.sin_addr.s_addr = vpn_addr;
            return real_bind(fd, (const struct sockaddr *)&copy, sizeof(copy));
        }
    }
    return real_bind(fd, addr, len);
}

int connect(int fd, const struct sockaddr *addr, socklen_t len) {
    if (needs_vpn(addr, len)) {
        ensure_bound(fd);
    }
    return real_connect(fd, addr, len);
}

ssize_t sendto(int fd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest, socklen_t addrlen) {
    if (needs_vpn(dest, addrlen)) {
        ensure_bound(fd);
    }
    return real_sendto(fd, buf, len, flags, dest, addrlen);
}

ssize_t sendmsg(int fd, const struct msghdr *msg, int flags) {
    if (msg != NULL && msg->msg_name != NULL &&
        needs_vpn((const struct sockaddr *)msg->msg_name, msg->msg_namelen)) {
        ensure_bound(fd);
    }
    return real_sendmsg(fd, msg, flags);
}

int sendmmsg(int fd, struct mmsghdr *msgvec, unsigned int vlen, int flags) {
    for (unsigned int i = 0; i < vlen; i++) {
        if (msgvec[i].msg_hdr.msg_name != NULL &&
            needs_vpn((const struct sockaddr *)msgvec[i].msg_hdr.msg_name,
                      msgvec[i].msg_hdr.msg_namelen)) {
            ensure_bound(fd);
            break;
        }
    }
    return real_sendmmsg(fd, msgvec, vlen, flags);
}

int socket(int domain, int type, int protocol) {
    int fd = real_socket(domain, type, protocol);
    if (fd >= 0 && domain == AF_INET6) {
        int one = 1;
        setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &one, sizeof(one));
    }
    return fd;
}

int getaddrinfo(const char *node, const char *service,
                const struct addrinfo *hints, struct addrinfo **res) {
    if (hints == NULL) {
        struct addrinfo ipv4_hints;
        memset(&ipv4_hints, 0, sizeof(ipv4_hints));
        ipv4_hints.ai_family = AF_INET;
        return real_getaddrinfo(node, service, &ipv4_hints, res);
    }
    if (hints->ai_family == AF_UNSPEC) {
        struct addrinfo ipv4_hints = *hints;
        ipv4_hints.ai_family = AF_INET;
        return real_getaddrinfo(node, service, &ipv4_hints, res);
    }
    return real_getaddrinfo(node, service, hints, res);
}
