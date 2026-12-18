# syntax=docker/dockerfile:1

# Stage 1: compile the entrypoint binary
FROM golang:1.27-alpine AS builder

WORKDIR /build

COPY entrypoint.go .

RUN CGO_ENABLED=0 GOOS=linux go build -o entrypoint entrypoint.go


# Stage 2: Compile the broker plugin against the Mosquitto v5 plugin API.
FROM alpine:3.24 AS plugin-builder

RUN apk add --no-cache build-base mosquitto-dev

COPY plugins/client_id_guard.c /src/client_id_guard.c

RUN cc -std=c11 -Wall -Wextra -Werror -fPIC -shared -fno-builtin -fno-stack-protector -nostdlib \
    -o /client_id_guard.so /src/client_id_guard.c


# Stage 3: Hardened image
FROM dhi.io/eclipse-mosquitto:2

COPY --from=builder /build/entrypoint /entrypoint

# The Ubuntu Mosquitto AppArmor profile permits plugins under /usr/lib/mosquitto.
COPY --from=plugin-builder /client_id_guard.so /usr/lib/mosquitto/client_id_guard.so

ENTRYPOINT ["/entrypoint"]
