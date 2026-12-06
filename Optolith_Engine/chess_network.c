
// chess_network.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
TODO
Add a simple handshake packet
Right now the host assumes it is white and the client is black.
That’s fine, but adding a tiny handshake makes it more robust:

Host sends: “I am white”

Client replies: “OK”

This also lets you add:

Player names

Version checking

Future features

Maybe let the host "choose" Color (if host is black -> client will be white)

TODO
Add a SYNC packet at game start

TODO
Add a “Rematch” functionality

TODO
Add a resign / draw system
TODO
Add sound cues for network events
TODO
Add printf logging for debugging

TODO
Add packet validation:
Check packet size

Check packet type

Check coordinates are 0–7

Check it’s actually that player’s turn

Check the move is legal
Add: packet size limits! & rate limiting & encryption?
TODO
HTML5 build -> multiplayer -> Replace TCP with WebSockets

*/


// TODO CHECK; working?
// NEW windows cross-compile version
#include "chess_network.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// PLATFORM DETECTION
#if defined(_WIN32) || defined(_WIN64)
#define CHESSNET_WINDOWS 1
#include <winsock2.h>
#include <ws2tcpip.h>
#if defined(_MSC_VER)
#pragma comment(lib, "ws2_32.lib")
#endif
#else
#define CHESSNET_POSIX 1
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#endif

// PLATFORM HELPERS

static void chessnet_init_platform(void) {
    #ifdef CHESSNET_WINDOWS
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);
    #endif
}

static void chessnet_shutdown_platform(void) {
    #ifdef CHESSNET_WINDOWS
    WSACleanup();
    #endif
}

static void chessnet_close_socket(int fd) {
    #ifdef CHESSNET_WINDOWS
    closesocket(fd);
    #else
    close(fd);
    #endif
}

void chessnet_make_nonblocking(int fd) {
    #ifdef CHESSNET_WINDOWS
    u_long mode = 1;
    ioctlsocket(fd, FIONBIO, &mode);
    #else
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    #endif
}

// Host a server (non-blocking)
ChessNetConnection* chessnet_host(int port) {
    chessnet_init_platform();

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) return NULL;

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    chessnet_make_nonblocking(server_fd);

    struct sockaddr_in addr = {0};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        chessnet_close_socket(server_fd);
        return NULL;
    }

    if (listen(server_fd, 1) < 0) {
        chessnet_close_socket(server_fd);
        return NULL;
    }

    int client_fd = accept(server_fd, NULL, NULL);

    ChessNetConnection* conn = calloc(1, sizeof(ChessNetConnection));
    if (!conn) {
        if (client_fd >= 0) chessnet_close_socket(client_fd);
        chessnet_close_socket(server_fd);
        return NULL;
    }

    conn->is_server = true;
    conn->listen_fd = server_fd;
    conn->socket_fd = -1;
    conn->connected = false;

    if (client_fd < 0) {
        return conn; // waiting for client
    }

    chessnet_make_nonblocking(client_fd);
    conn->socket_fd = client_fd;
    conn->connected = true;

    chessnet_close_socket(server_fd);
    conn->listen_fd = -1;

    conn->js_reported_close = false;
    return conn;
}

// Connect as client (non-blocking)
ChessNetConnection* chessnet_connect(const char* ip, int port) {
    chessnet_init_platform();

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return NULL;

    chessnet_make_nonblocking(fd);

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(port);
    inet_pton(AF_INET, ip, &addr.sin_addr);

    int result = connect(fd, (struct sockaddr*)&addr, sizeof(addr));
    #if defined(CHESSNET_WINDOWS)
    if (result < 0) {
        int err = WSAGetLastError();
        if (err != WSAEWOULDBLOCK && err != WSAEINPROGRESS) {
            chessnet_close_socket(fd);
            return NULL;
        }
    }
    #else
    if (result < 0 && errno != EINPROGRESS) {
        chessnet_close_socket(fd);
        return NULL;
    }
    #endif

    ChessNetConnection* conn = calloc(1, sizeof(ChessNetConnection));
    if (!conn) {
        chessnet_close_socket(fd);
        return NULL;
    }

    conn->socket_fd = fd;
    conn->listen_fd = -1;
    conn->connected = false;
    conn->is_server = false;

    return conn;
}

// Close connection
void chessnet_close(ChessNetConnection* conn) {
    if (!conn) return;

    if (conn->socket_fd >= 0)
        chessnet_close_socket(conn->socket_fd);

    if (conn->listen_fd >= 0)
        chessnet_close_socket(conn->listen_fd);

    free(conn);
    chessnet_shutdown_platform();
}

// Send raw data
bool chessnet_send(ChessNetConnection* conn, const void* data, int size) {
    if (!conn || !conn->connected) return false;
    int sent = send(conn->socket_fd, (const char*)data, size, 0);
    return sent == size;
}

// Receive raw data (non-blocking)
int chessnet_recv(ChessNetConnection* conn, void* buffer, int max_size) {
    if (!conn || !conn->connected) return -1;

    int r = recv(conn->socket_fd, (char*)buffer, max_size, 0);

    if (r == 0) {
        conn->connected = false;
    } else if (r < 0) {
        #if defined(CHESSNET_WINDOWS)
        int err = WSAGetLastError();
        if (err != WSAEWOULDBLOCK && err != WSAEINPROGRESS) {
            conn->connected = false;
        }
        #else
        //if (errno != EWOULDBLOCK && errno != EAGAIN) {  BUG
        if (errno != EAGAIN) {   // EWOULDBLOCK == EAGAIN on Linux
            conn->connected = false;
        }
        #endif
    }

    return r;
}

// High-level: send move
bool chessnet_send_move(ChessNetConnection* conn, NetMovePacket* move) {
    printf("[C] chessnet_send_move: from (%d,%d) to (%d,%d)\n",
           move->from_x, move->from_y, move->to_x, move->to_y);

    NetPacketHeader hdr;
    hdr.type = NET_PACKET_MOVE;
    hdr.size = sizeof(NetMovePacket);

    if (!chessnet_send(conn, &hdr, sizeof(hdr))) {
        printf("[C] chessnet_send_move: FAILED sending header\n");
        return false;
    }

    if (!chessnet_send(conn, move, sizeof(NetMovePacket))) {
        printf("[C] chessnet_send_move: FAILED sending payload\n");
        return false;
    }

    printf("[C] chessnet_send_move: SUCCESS\n");
    return true;
}

// High-level: poll packet
bool chessnet_poll_packet(ChessNetConnection* conn,
                          NetPacketHeader* out_header,
                          void* out_payload,
                          int max_payload) {
    if (!conn || !conn->connected) return false;

    // 1) Read as much as we can from the socket into the recv buffer
    for (;;) {
        if (conn->recv_size >= NET_RECV_BUFFER_SIZE) {
            // Buffer full; stop reading for now
            break;
        }

        int free_space = NET_RECV_BUFFER_SIZE - conn->recv_size;
        int r = recv(conn->socket_fd,
                     (char*)conn->recv_buf + conn->recv_size,
                     free_space,
                     0);

        if (r > 0) {
            conn->recv_size += r;
            continue; // try to read more
        }

        if (r == 0) {
            // Clean disconnect
            conn->connected = false;
            return false;
        }

        if (r < 0) {
            //if (errno == EWOULDBLOCK || errno == EAGAIN) {
            if (errno == EAGAIN) {
                // No more data for now
                break;
            } else {
                // Real error
                conn->connected = false;
                return false;
            }
        }
    }

    // 2) Do we have enough for a header?
    if (conn->recv_size < (int)sizeof(NetPacketHeader)) {
        return false; // wait for more data
    }

    // Peek header
    NetPacketHeader hdr;
    memcpy(&hdr, conn->recv_buf, sizeof(NetPacketHeader));

    if (hdr.size > max_payload) {
        // Oversized packet → drop connection
        conn->connected = false;
        return false;
    }

    int total_needed = (int)sizeof(NetPacketHeader) + (int)hdr.size;
    if (conn->recv_size < total_needed) {
        // Not enough data yet for full packet
        return false;
    }

    // 3) We have a full packet → copy out
    memcpy(out_header, &hdr, sizeof(NetPacketHeader));
    memcpy(out_payload,
           conn->recv_buf + sizeof(NetPacketHeader),
           hdr.size);

    // 4) Consume from buffer (shift remaining bytes down)
    int remaining = conn->recv_size - total_needed;
    if (remaining > 0) {
        memmove(conn->recv_buf,
                conn->recv_buf + total_needed,
                remaining);
    }
    conn->recv_size = remaining;

    return true;
}

// Utility
bool chessnet_is_connected(ChessNetConnection* conn) {
    return conn && conn->connected;
}




























/* OLD
// chess_network.c

#include "chess_network.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>     // close()
#include <fcntl.h>      // fcntl()
#include <arpa/inet.h>  // sockets
#include <sys/socket.h>
#include <sys/types.h>
#include <string.h>     // memcpy

// DESKTOP / NATIVE BACKEND

// Internal helpers
static int make_socket_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void chessnet_make_nonblocking(int fd) {
    make_socket_nonblocking(fd);
}

// Host a server (non-blocking)
ChessNetConnection* chessnet_host(int port) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) return NULL;

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (make_socket_nonblocking(server_fd) < 0) {
        close(server_fd);
        return NULL;
    }

    struct sockaddr_in addr = {0};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(server_fd);
        return NULL;
    }

    if (listen(server_fd, 1) < 0) {
        close(server_fd);
        return NULL;
    }

    // Try immediate accept
    int client_fd = accept(server_fd, NULL, NULL);

    ChessNetConnection* conn = calloc(1, sizeof(ChessNetConnection));
    if (!conn) {
        if (client_fd >= 0) close(client_fd);
        close(server_fd);
        return NULL;
    }

    conn->is_server = true;
    conn->listen_fd = server_fd;  // host always starts with a listening socket
    conn->socket_fd = -1;         // initialize
    conn->connected = false;

    // CASE 1: No client yet → return waiting host
    if (client_fd < 0) {
        return conn;
    }

    // CASE 2: Client connected immediately
    if (make_socket_nonblocking(client_fd) < 0) {
        close(client_fd);
        close(server_fd);
        free(conn);
        return NULL;
    }

    conn->socket_fd = client_fd;
    conn->connected = true;

    // We no longer need the listening socket
    close(server_fd);
    conn->listen_fd = -1;

    conn->js_reported_close = false;

    return conn;
}

// Connect as client (non-blocking)
ChessNetConnection* chessnet_connect(const char* ip, int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return NULL;

    // Make socket non-blocking BEFORE connect
    if (make_socket_nonblocking(fd) < 0) {
        close(fd);
        return NULL;
    }

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(port);
    inet_pton(AF_INET, ip, &addr.sin_addr);

    // Non-blocking connect: may return -1 with EINPROGRESS, which is fine
    int result = connect(fd, (struct sockaddr*)&addr, sizeof(addr));
    if (result < 0) {
        if (errno != EINPROGRESS) {
            close(fd);
            return NULL;
        }
    }

    ChessNetConnection* conn = calloc(1, sizeof(ChessNetConnection));
    if (!conn) {
        close(fd);
        return NULL;
    }

    conn->socket_fd = fd;
    conn->listen_fd = -1;    // client never listens
    conn->connected = false; // will become true when connect completes
    conn->is_server = false;

    return conn;
}

// Close connection
void chessnet_close(ChessNetConnection* conn) {
    if (!conn) return;

    if (conn->socket_fd >= 0)
        close(conn->socket_fd);

    if (conn->listen_fd >= 0)
        close(conn->listen_fd);

    free(conn);
}

// Send raw data
bool chessnet_send(ChessNetConnection* conn, const void* data, int size) {
    if (!conn || !conn->connected) return false;
    int sent = send(conn->socket_fd, data, size, 0);
    return sent == size;
}

// Receive raw data (non-blocking)
int chessnet_recv(ChessNetConnection* conn, void* buffer, int max_size) {
    if (!conn || !conn->connected) return -1;

    int r = recv(conn->socket_fd, buffer, max_size, 0);

    if (r == 0) {
        // Clean disconnect
        conn->connected = false;
    } else if (r < 0) {
        if (errno != EWOULDBLOCK && errno != EAGAIN) {
            // Real error → disconnect
            conn->connected = false;
        }
    }

    return r;
}

// High-level: send move
bool chessnet_send_move(ChessNetConnection* conn, NetMovePacket* move) {
    printf("[C] chessnet_send_move: from (%d,%d) to (%d,%d)\n",
           move->from_x, move->from_y, move->to_x, move->to_y);

    NetPacketHeader hdr;
    hdr.type = NET_PACKET_MOVE;
    hdr.size = sizeof(NetMovePacket);

    if (!chessnet_send(conn, &hdr, sizeof(hdr))) {
        printf("[C] chessnet_send_move: FAILED sending header\n");
        return false;
    }

    if (!chessnet_send(conn, move, sizeof(NetMovePacket))) {
        printf("[C] chessnet_send_move: FAILED sending payload\n");
        return false;
    }

    printf("[C] chessnet_send_move: SUCCESS\n");
    return true;
}

// High-level: poll packet
bool chessnet_poll_packet(ChessNetConnection* conn,
                          NetPacketHeader* out_header,
                          void* out_payload,
                          int max_payload) {
    if (!conn || !conn->connected) return false;

    // 1) Read as much as we can from the socket into the recv buffer
    for (;;) {
        if (conn->recv_size >= NET_RECV_BUFFER_SIZE) {
            // Buffer full; stop reading for now
            break;
        }

        int free_space = NET_RECV_BUFFER_SIZE - conn->recv_size;
        int r = recv(conn->socket_fd,
                     conn->recv_buf + conn->recv_size,
                     free_space,
                     0);

        if (r > 0) {
            conn->recv_size += r;
            continue; // try to read more
        }

        if (r == 0) {
            // Clean disconnect
            conn->connected = false;
            return false;
        }

        if (r < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                // No more data for now
                break;
            } else {
                // Real error
                conn->connected = false;
                return false;
            }
        }
    }

    // 2) Do we have enough for a header?
    if (conn->recv_size < (int)sizeof(NetPacketHeader)) {
        return false; // wait for more data
    }

    // Peek header
    NetPacketHeader hdr;
    memcpy(&hdr, conn->recv_buf, sizeof(NetPacketHeader));

    if (hdr.size > max_payload) {
        // Oversized packet → drop connection
        conn->connected = false;
        return false;
    }

    int total_needed = (int)sizeof(NetPacketHeader) + (int)hdr.size;
    if (conn->recv_size < total_needed) {
        // Not enough data yet for full packet
        return false;
    }

    // 3) We have a full packet → copy out
    memcpy(out_header, &hdr, sizeof(NetPacketHeader));
    memcpy(out_payload,
           conn->recv_buf + sizeof(NetPacketHeader),
           hdr.size);

    // 4) Consume from buffer (shift remaining bytes down)
    int remaining = conn->recv_size - total_needed;
    if (remaining > 0) {
        memmove(conn->recv_buf,
                conn->recv_buf + total_needed,
                remaining);
    }
    conn->recv_size = remaining;

    return true;
}

// Utility
bool chessnet_is_connected(ChessNetConnection* conn) {
    return conn && conn->connected;
}
*/
