FROM node:22-alpine AS frontend-build

WORKDIR /frontend
COPY frontend/package*.json ./
RUN npm ci
COPY frontend/ ./
RUN npm run build


FROM ubuntu:24.04 AS backend-build

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    gcc-14 \
    g++-14 \
    cmake \
    git \
    ca-certificates \
    libssl-dev \
    libcurl4-openssl-dev \
    libsqlite3-dev \
    libmariadb-dev \
    python3 \
    && rm -rf /var/lib/apt/lists/*

# sqlpp23 requires C++23 "deducing this" (P0847) — GCC 14+, not in noble's default GCC 13
ENV CC=gcc-14 CXX=g++-14

WORKDIR /src
COPY backend/ ./

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel "$(nproc)"


FROM ubuntu:24.04 AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libssl3t64 \
    libcurl4t64 \
    libsqlite3-0 \
    libmariadb3 \
    ca-certificates \
    wget \
    && rm -rf /var/lib/apt/lists/*

RUN useradd -r -s /bin/false appuser
WORKDIR /app

COPY --from=backend-build /src/build/license_server ./license_server
COPY --from=frontend-build /frontend/dist ./static

RUN mkdir -p data && chown -R appuser:appuser /app
USER appuser

EXPOSE 8080

HEALTHCHECK --interval=30s --timeout=5s --start-period=15s --retries=3 CMD wget -qO- http://localhost:8080/api/v1/auth/login || exit 1

ENTRYPOINT ["./license_server"]
