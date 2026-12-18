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

# Keep destination directories created by COPY traversable by the broker user.
COPY --from=plugin-builder --chmod=0755 /client_id_guard.so /usr/local/lib/client_id_guard.so

ENTRYPOINT ["/entrypoint"]
