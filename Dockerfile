FROM node:22-alpine AS frontend-build

WORKDIR /frontend
COPY frontend/package*.json ./
RUN npm ci
COPY frontend/ ./
RUN npm run build


FROM debian:bookworm-slim AS backend-build

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    git \
    ca-certificates \
    libssl-dev \
    libcurl4-openssl-dev \
    libsqlite3-dev \
    libmariadb-dev \
    python3 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY backend/ ./

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --parallel "$(nproc)"


FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libssl3 \
    libcurl4 \
    libsqlite3-0 \
    libmariadb3 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

RUN useradd -r -s /bin/false appuser
WORKDIR /app

COPY --from=backend-build /src/build/license_server ./license_server
COPY --from=frontend-build /frontend/dist ./static

RUN mkdir -p data && chown -R appuser:appuser /app
USER appuser

EXPOSE 8080

ENTRYPOINT ["./license_server"]
CMD ["config.yml"]
