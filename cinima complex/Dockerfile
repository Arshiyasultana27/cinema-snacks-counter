FROM gcc:13-bookworm AS builder
WORKDIR /app
COPY src ./src
RUN gcc -std=gnu11 -O2 -Wall -Wextra src/server.c src/billing.c src/json_util.c -o cinema_server

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=builder /app/cinema_server ./cinema_server
COPY public ./public
EXPOSE 8080
CMD ["./cinema_server"]
