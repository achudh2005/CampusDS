#ifndef NET_COMPAT_H
#define NET_COMPAT_H

/*
 * Cross-platform socket compatibility layer (Windows Winsock2 + POSIX/Linux).
 */

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
static inline int net_last_error(void) {
    return WSAGetLastError();
}
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>

typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR   (-1)
#define closesocket close

static inline int net_last_error(void) {
    return errno;
}
#endif

#endif // NET_COMPAT_H
