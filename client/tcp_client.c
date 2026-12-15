#define _POSIX_C_SOURCE 200112L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>

/* TCP is a byte stream. Our protocol uses one newline-terminated line.
   One-byte reads keep this helper easy to inspect, not optimized. */
static ssize_t read_line(int fd, char *buf, size_t capacity)
{
    size_t used = 0;
    while (used + 1 < capacity) {
        ssize_t n = read(fd, buf + used, 1);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) {
            if (used == 0) return 0;
            errno = EPROTO; /* incomplete line */
            return -1;
        }
        if (buf[used++] == '\n') {
            buf[used] = '\0';
            return (ssize_t)used;
        }
    }
    errno = EMSGSIZE;
    return -1;
}

/* write() can send fewer bytes than requested. */
static int write_all(int fd, const char *buf, size_t length)
{
    size_t sent = 0;
    while (sent < length) {
        ssize_t n = write(fd, buf + sent, length - sent);
        if (n < 0) {
            if (errno == EINTR) continue;
            perror("write");
            return -1;
        }
        if (n == 0) { errno = EIO; perror("write"); return -1; }
        sent += (size_t)n;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int fd = -1, status = EXIT_FAILURE;
    char buf[1024], *end;
    ssize_t n;

    if (argc != 3) {
        fprintf(stderr, "usage: %s HOST PORT\n", argv[0]);
        return EXIT_FAILURE;
    }

    errno = 0;
    long port = strtol(argv[2], &end, 10);
    if (errno || *end || end == argv[2] || port < 1 || port > 65535) {
        fprintf(stderr, "invalid port\n");
        return EXIT_FAILURE;
    }

    char port_str[6];
    snprintf(port_str, sizeof(port_str), "%ld", port);

    signal(SIGPIPE, SIG_IGN);

    struct addrinfo hints = {0};
    struct addrinfo *res = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int gai_err = getaddrinfo(argv[1], port_str, &hints, &res);
    if (gai_err != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(gai_err));
        return EXIT_FAILURE;
    }

    for (struct addrinfo *rp = res; rp != NULL; rp = rp->ai_next) {
        /* STEP 1: socket */
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) {
            continue;
        }

        /* STEP 2: connect to the SERVER address and port */
        if (connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            break;
        }

        close(fd);
        fd = -1;
    }

    freeaddrinfo(res);

    if (fd < 0) {
        perror("connect");
        goto done;
    }

    puts("connected; type a short line, Enter to send, Ctrl+D to quit");
    status = EXIT_SUCCESS;

    for (;;) {
        printf("client > "); fflush(stdout);
        if (!fgets(buf, sizeof(buf), stdin)) break;
        if (!strchr(buf, '\n')) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            fprintf(stderr, "use a newline-terminated line under 1023 bytes\n");
            continue;
        }
        /* STEP 3: write/read on the same connected socket */
        if (write_all(fd, buf, strlen(buf)) < 0) { status = EXIT_FAILURE; break; }
        n = read_line(fd, buf, sizeof(buf));
        if (n < 0) { perror("read_line"); status = EXIT_FAILURE; break; }
        if (n == 0) { puts("server closed connection"); break; }
        printf("server -> %s", buf);
    }

done:
    /* STEP 4: close */
    if (fd >= 0) close(fd);
    return status;
}