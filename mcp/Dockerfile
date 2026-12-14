# SPDX-License-Identifier: MPL-2.0
# MuckeFM's MCP server in a container, for Claude Code without Node.js on the computer. Docker can't reach the USB cable on
# Windows and macOS, so it reaches the FM-1 through the Companion (tab 6, "Let Claude use the FM-1 through this page").
#   docker build -t muckefm-mcp https://github.com/marcvannuffel/MuckeFM.git#main:mcp
#   claude mcp add muckefm -- docker run -i --rm -p 127.0.0.1:7466:7466 -v "$HOME/MuckeFM:/root/MuckeFM" muckefm-mcp
FROM node:20-slim
WORKDIR /app
COPY package.json package-lock.json ./
RUN npm ci --omit=dev --no-audit --no-fund --loglevel=error
COPY src ./src
COPY vendor ./vendor
COPY dist ./dist
COPY docs ./docs
# the bridge listens inside the container; publish it on the computer's 127.0.0.1 only (-p 127.0.0.1:7466:7466)
ENV MUCKEFM_BRIDGE_HOST=0.0.0.0
EXPOSE 7466
CMD ["node", "src/server.js"]
