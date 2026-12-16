# The operation check (tools/check.sh): the emulator (fm1-live, built by tools/check.sh into a volume) runs the real
# firmware headless, and a Python script plays it over its remote-control WebSocket.
FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
      python3 python3-websocket zbar-tools libasound2 libx11-6 libxkbcommon0 libxcursor1 libxrandr2 libxi6 libxext6 \
    && rm -rf /var/lib/apt/lists/*
