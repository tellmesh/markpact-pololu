# syntax=docker/dockerfile:1.7

ARG GO_VERSION=1.23

FROM --platform=$BUILDPLATFORM golang:${GO_VERSION}-bookworm AS host-build
WORKDIR /src/src/host
COPY src/host/go.mod ./go.mod
COPY src/host/cmd ./cmd
ARG TARGETOS=linux
ARG TARGETARCH=amd64
ARG TARGETARM=
RUN --mount=type=cache,target=/go/pkg/mod \
    --mount=type=cache,target=/root/.cache/go-build \
    set -eux; \
    if [ -n "$TARGETARM" ]; then export GOARM="$TARGETARM"; fi; \
    CGO_ENABLED=0 GOOS="$TARGETOS" GOARCH="$TARGETARCH" \
      go build -trimpath -ldflags='-s -w' -o /out/uritic-host ./cmd/uritic-host

FROM debian:bookworm-slim AS pololu-tic
ARG POLOLU_TIC_URL=https://www.pololu.com/file/0J1348/pololu-tic-1.8.1-linux-x86.tar.xz
RUN set -eux; \
    apt-get update; \
    apt-get install -y --no-install-recommends ca-certificates curl xz-utils tar; \
    rm -rf /var/lib/apt/lists/*; \
    curl -fsSL "$POLOLU_TIC_URL" -o /tmp/pololu-tic.tar.xz; \
    mkdir -p /opt/pololu-tic; \
    tar -xJf /tmp/pololu-tic.tar.xz --strip-components=1 -C /opt/pololu-tic; \
    test -x /opt/pololu-tic/ticcmd; \
    /opt/pololu-tic/ticcmd --version || true

FROM debian:bookworm-slim AS runtime
LABEL org.opencontainers.image.title="UriTic T249 Docker PC runtime"
LABEL org.opencontainers.image.description="HTTP + MQTT URI bridge for Pololu Tic T249 over USB/ticcmd"
LABEL org.opencontainers.image.source="https://github.com/markpact/marksync"
LABEL org.markpact.pack.id="pololu-tic-t249-stepper"
LABEL org.markpact.runtime.profile="docker-pc-usb-ticcmd"
LABEL org.markpact.uri.scheme="stepper"
LABEL org.markpact.uri.http.call="POST /uri/call"
LABEL org.markpact.uri.http.routes="GET /uri/routes"
LABEL org.markpact.uri.mqtt.call="uritic/tic-t249/call/{request_id}"
LABEL org.markpact.uri.mqtt.response="uritic/tic-t249/response/{request_id}"
LABEL org.markpact.uri.example='{"uri":"stepper://tic-t249/axis/x/command/move-relative","payload":{"steps":100,"speed_sps":200},"context":{"approved":true,"dry_run":true,"environment":"mock"}}'

RUN set -eux; \
    apt-get update; \
    apt-get install -y --no-install-recommends ca-certificates curl usbutils procps; \
    rm -rf /var/lib/apt/lists/*

COPY --from=host-build /out/uritic-host /usr/local/bin/uritic-host
COPY --from=pololu-tic /opt/pololu-tic /opt/pololu-tic
RUN ln -sf /opt/pololu-tic/ticcmd /usr/local/bin/ticcmd

WORKDIR /app
COPY src/web /app/web
COPY markpacts /app/markpacts
COPY flows /app/flows
COPY profiles /app/profiles

ENV TICCMD=/usr/local/bin/ticcmd \
    URITIC_WEB_DIR=/app/web \
    URITIC_RUNTIME_PROFILE=docker-pc-usb-ticcmd \
    URITIC_IMAGE=markpact/uritic-pc:0.1.0 \
    URITIC_MQTT_BROKER=tcp://mqtt:1883 \
    URITIC_MQTT_BASE=uritic/tic-t249 \
    URITIC_MQTT_CLIENT_ID=uritic-docker-pc \
    URITIC_MAX_STEPS=100000

EXPOSE 8791
HEALTHCHECK --interval=10s --timeout=3s --start-period=5s --retries=3 \
  CMD curl -fsS http://127.0.0.1:8791/healthz >/dev/null || exit 1

# The container intentionally runs as root by default so ticcmd can open USB
# device nodes mounted from /dev/bus/usb. For a hardened deployment, map a
# stable udev device/group and run with a non-root user.
ENTRYPOINT ["/usr/local/bin/uritic-host"]
CMD ["--listen", ":8791", "--ticcmd", "/usr/local/bin/ticcmd", "--web-dir", "/app/web"]
