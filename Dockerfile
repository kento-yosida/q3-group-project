FROM gcc:14
WORKDIR /app
COPY server/tcp_server.c .
RUN gcc -Wall -Wextra -O2 tcp_server.c -o tcp_server -pthread
EXPOSE 5000
CMD ["./tcp_server"]
