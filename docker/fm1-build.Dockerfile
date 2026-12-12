# FM-1 firmware build: Debian x86-64 with Python, Pillow and fontTools for Fune's build.
# The JieLi toolchain is mounted at /opt/jieli (not baked into the image).
ARG BASE=mcr.microsoft.com/devcontainers/python:3-bookworm
FROM ${BASE}
# Optional extra CA (a proxy's); tools/docker-env.sh puts it here, else the file is empty.
COPY extra-ca.crt /usr/local/share/ca-certificates/extra-ca.crt
RUN update-ca-certificates >/dev/null 2>&1 || true
# apt over HTTPS (some proxies only tunnel HTTPS)
RUN sed -i 's#http://deb.debian.org#https://deb.debian.org#g' /etc/apt/sources.list.d/*.sources /etc/apt/sources.list 2>/dev/null; \
    apt-get update && apt-get install -y --no-install-recommends libraqm0 && rm -rf /var/lib/apt/lists/*
ENV PIP_CERT=/etc/ssl/certs/ca-certificates.crt
RUN pip install --no-cache-dir pillow fonttools
WORKDIR /work
