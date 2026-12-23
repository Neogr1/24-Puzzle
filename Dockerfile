FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ make cmake zlib1g-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY CMakeLists.txt .
COPY src/ src/
COPY research/ research/
COPY web/relative.cpp web/relative.cpp
ARG BUILD_JOBS=2
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    && cmake --build build --target puzzle24 puzzle24_beam puzzle24_relative --parallel "$BUILD_JOBS"

FROM python:3.12-slim-bookworm
RUN apt-get update && apt-get install -y --no-install-recommends libstdc++6 zlib1g && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /app/build/puzzle24 /app/puzzle24
COPY --from=build /app/build/puzzle24_beam /app/puzzle24_beam
COPY --from=build /app/build/puzzle24_relative /app/puzzle24_relative
COPY research/rank/weights.txt research/rank/
COPY research/cross/second.txt research/cross/
COPY research/diversity/delta.txt research/diversity/
COPY research/neighbors/*.txt research/neighbors/
RUN mkdir -p /app/db
COPY web/ web/
COPY benchmarks/*.txt benchmarks/*_summary.csv benchmarks/
EXPOSE 8080
CMD ["python","web/server.py","--host","0.0.0.0","--solver","/app/puzzle24"]
