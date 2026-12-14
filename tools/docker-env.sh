# Sourced by the build scripts: proxy and CA settings for Docker, when this machine has them.
# CCR_CA: a CA bundle to trust inside containers (default /root/.ccr/ca-bundle.crt if present).
CA="${CCR_CA:-/root/.ccr/ca-bundle.crt}"
DOCKER_NET=""; DOCKER_ENV=""; DOCKER_CA=""
if [ -n "${https_proxy:-$HTTPS_PROXY}" ]; then
  DOCKER_NET="--network host"
  for v in http_proxy https_proxy no_proxy HTTP_PROXY HTTPS_PROXY NO_PROXY; do
    eval "val=\${$v:-}"; [ -n "$val" ] && DOCKER_ENV="$DOCKER_ENV -e $v=$val"
  done
fi
if [ -f "$CA" ]; then
  cp "$CA" "$ROOT/docker/extra-ca.crt"
  DOCKER_CA="-v $CA:/etc/ssl/certs/extra-ca.pem:ro -e SSL_CERT_FILE=/etc/ssl/certs/extra-ca.pem -e CARGO_HTTP_CAINFO=/etc/ssl/certs/extra-ca.pem -e GIT_SSL_CAINFO=/etc/ssl/certs/extra-ca.pem"
else
  : > "$ROOT/docker/extra-ca.crt"
fi
BUILD_ARGS="$DOCKER_NET"
for v in http_proxy https_proxy no_proxy; do eval "val=\${$v:-}"; [ -n "$val" ] && BUILD_ARGS="$BUILD_ARGS --build-arg $v=$val"; done
# The Fune tree every build uses: the submodule with patches/fune applied (tools/fune-src.sh makes it when it is missing)
FUNE="$ROOT/build/fune-src"
[ -f "$FUNE/CMakeLists.txt" ] || sh "$ROOT/tools/fune-src.sh"
# Windows (Git Bash, no WSL): the container's paths (-w /work, -e X=/opt/..) as they are, not turned into C:\...; the
# build context and the Dockerfile, which the Docker CLI reads on this computer, as C:/... (cygpath)
if command -v cygpath >/dev/null 2>&1; then
  docker() {
    if [ "$1" = build ]; then
      _n=$#
      for _a do case "$_a" in /*) [ -e "$_a" ] && _a=$(cygpath -m "$_a") ;; esac; set -- "$@" "$_a"; done
      shift "$_n"
    fi
    MSYS_NO_PATHCONV=1 command docker "$@"
  }
fi
