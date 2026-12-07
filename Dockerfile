FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ make cmake zlib1g-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY CMakeLists.txt .
COPY src/ src/
COPY tests/ tests/
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j2 && ctest --test-dir build --output-on-failure
RUN ./build/puzzle24 generate --pdb 55554

FROM python:3.12-slim-bookworm
RUN apt-get update && apt-get install -y --no-install-recommends libstdc++6 zlib1g && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /app/build/puzzle24 /app/puzzle24
COPY --from=build /app/db /app/db
COPY web/ web/
COPY benchmarks/korf50.txt benchmarks/deepcubea100.txt benchmarks/direct_zero_summary.csv benchmarks/portfolio_summary.csv benchmarks/hybrid_summary.csv benchmarks/fast_state_summary.csv benchmarks/fast_lines_summary.csv benchmarks/grouped_open_summary.csv benchmarks/
EXPOSE 8080
CMD ["python","web/server.py","--host","0.0.0.0","--solver","/app/puzzle24"]
