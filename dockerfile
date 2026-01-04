FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
      build-essential \
      ca-certificates \
      cmake \
      git \
      ninja-build \
      pkg-config \
      postgresql-client && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt,sharing=locked \
    mkdir -p build && cd build && \
    cmake -G "Ninja" -DCMAKE_BUILD_TYPE=Release -DCMAKE_RUNTIME_OUTPUT_DIRECTORY=./bin .. && \
    cmake --build . --config Release

RUN if [ -f build/bin/Monitoring_Agent ]; then chmod +x build/bin/Monitoring_Agent; fi

#COPY docker/wait-for-postgres.sh /usr/local/bin/wait-for-postgres.sh
#RUN chmod +x /usr/local/bin/wait-for-postgres.sh

EXPOSE 8080

CMD ["./build/bin/Monitoring_Agent"]
