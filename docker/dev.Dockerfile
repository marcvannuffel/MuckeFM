# Desktop build of Fune's tools (fune-plugin-check) and our plugins as shared libraries.
ARG BASE=mcr.microsoft.com/devcontainers/python:3-bookworm
FROM ${BASE}
COPY extra-ca.crt /usr/local/share/ca-certificates/extra-ca.crt
RUN update-ca-certificates >/dev/null 2>&1 || true
RUN sed -i 's#http://deb.debian.org#https://deb.debian.org#g' /etc/apt/sources.list.d/*.sources /etc/apt/sources.list 2>/dev/null; \
    apt-get update && apt-get install -y --no-install-recommends cmake build-essential pkg-config libsdl2-dev libraqm0 \
    && rm -rf /var/lib/apt/lists/*
ENV PIP_CERT=/etc/ssl/certs/ca-certificates.crt
RUN pip install --no-cache-dir pillow fonttools
WORKDIR /work
