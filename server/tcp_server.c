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
#include <pthread.h>

#define DEFAULT_PORT "5000"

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

static int parse_port_str(const char *str, char out_port[6])
{
    if (str == NULL || *str == '\0') return -1;
    errno = 0;
    char *end = NULL;
    long port = strtol(str, &end, 10);
    if (errno != 0 || end == str || *end != '\0' || port < 1 || port > 65535) {
        return -1;
    }
    snprintf(out_port, 6, "%ld", port);
    return 0;
}

static int resolve_listen_port(int argc, char **argv, char out_port[6])
{
    if (argc >= 2) {
        if (parse_port_str(argv[1], out_port) != 0) {
            fprintf(stderr, "invalid port argument: %s\n", argv[1]);
            return -1;
        }
        return 0;
    }

    const char *env_port = getenv("PORT");
    if (env_port != NULL && *env_port != '\0') {
        if (parse_port_str(env_port, out_port) != 0) {
            fprintf(stderr, "invalid PORT environment variable: %s\n", env_port);
            return -1;
        }
        return 0;
    }

    snprintf(out_port, 6, "%s", DEFAULT_PORT);
    return 0;
}

static int handle_client(int client_fd)
{
    char buf[1024];
    ssize_t n;

    while ((n = read_line(client_fd, buf, sizeof(buf))) > 0) {
        printf("client -> %s", buf);
        fflush(stdout);

        char cmd[32];
        char response[128];
        int a, b;

        if (sscanf(buf, "%31s", cmd) != 1) {
            snprintf(response, sizeof(response),
                     "ERROR unknown-command\n");

        } else if (strcmp(cmd, "ADD") == 0) {
            if (sscanf(buf, "ADD %d %d", &a, &b) == 2) {
                snprintf(response, sizeof(response), "OK %d\n", a + b);
            } else {
                snprintf(response, sizeof(response),
                         "ERROR invalid-argument\n");
            }

        } else if (strcmp(cmd, "SUB") == 0) {
            if (sscanf(buf, "SUB %d %d", &a, &b) == 2) {
                snprintf(response, sizeof(response), "OK %d\n", a - b);
            } else {
                snprintf(response, sizeof(response),
                         "ERROR invalid-argument\n");
            }

        } else if (strcmp(cmd, "MUL") == 0) {
            if (sscanf(buf, "MUL %d %d", &a, &b) == 2) {
                snprintf(response, sizeof(response), "OK %d\n", a * b);
            } else {
                snprintf(response, sizeof(response),
                         "ERROR invalid-argument\n");
            }

        } else {
            snprintf(response, sizeof(response),
                     "ERROR unknown-command\n");
        }

        if (write_all(client_fd, response, strlen(response)) < 0) {
            return -1;
        }
    }

    if (n < 0) {
        perror("read_line");
        return -1;
    }

    puts("connection closed");
    return 0;
}

static void *client_worker(void *arg)
{
    int client_fd = *(int *)arg;
    free(arg);

    handle_client(client_fd);

    close(client_fd);
    return NULL;
}

int main(int argc, char **argv)
{
    int listen_fd = -1;
    int status = EXIT_FAILURE;
    char port_str[6];
    struct addrinfo hints = {0};
    struct addrinfo *res = NULL;

    if (argc > 2) {
        fprintf(stderr, "usage: %s [PORT]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (resolve_listen_port(argc, argv, port_str) != 0) {
        return EXIT_FAILURE;
    }

    signal(SIGPIPE, SIG_IGN);

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int gai_err = getaddrinfo(NULL, port_str, &hints, &res);
    if (gai_err != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(gai_err));
        return EXIT_FAILURE;
    }

    for (struct addrinfo *rp = res; rp != NULL; rp = rp->ai_next) {
        listen_fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (listen_fd < 0) {
            continue;
        }

        int yes = 1;
        if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR,
                       &yes, sizeof(yes)) < 0) {
            perror("setsockopt");
            close(listen_fd);
            listen_fd = -1;
            continue;
        }

        if (rp->ai_family == AF_INET6) {
            int no = 0;
            setsockopt(listen_fd, IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
        }

        if (bind(listen_fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            break;
        }

        close(listen_fd);
        listen_fd = -1;
    }

    freeaddrinfo(res);

    if (listen_fd < 0) {
        perror("bind");
        goto done;
    }

    if (listen(listen_fd, 5) < 0) {
        perror("listen");
        goto done;
    }

    printf("LISTEN *:%s\n", port_str);
    fflush(stdout);

    status = EXIT_SUCCESS;

    for (;;) {
        int client_fd = accept(listen_fd, NULL, NULL);

        if (client_fd < 0) {
            if (errno == EINTR) continue;
            perror("accept");
            status = EXIT_FAILURE;
            break;
        }

        printf("connected: client_fd=%d\n", client_fd);
        fflush(stdout);

        int *arg = malloc(sizeof(int));

        if (arg == NULL) {
            perror("malloc");
            close(client_fd);
            continue;
        }

        *arg = client_fd;

        pthread_t tid;
        int rc = pthread_create(&tid, NULL, client_worker, arg);

        if (rc != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(rc));
            free(arg);
            close(client_fd);
            continue;
        }

        rc = pthread_detach(tid);
        if (rc != 0) {
            fprintf(stderr, "pthread_detach: %s\n", strerror(rc));
            pthread_join(tid, NULL);
        }
    }

done:
    if (listen_fd >= 0) close(listen_fd);
    return status;
}