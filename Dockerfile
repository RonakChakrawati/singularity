# Singularity submission image (Submission Guide §3):
# - C++ exchange engine is compiled inside the image (Linux), never from a laptop binary.
# - Python programs are stdlib-only by design (pandas/numpy installed anyway per the guide example).
# - Commands in horizon.yaml run from WORKDIR /app with no internet at runtime.

FROM gcc:14 AS cpp-builder
RUN apt-get update && apt-get install -y --no-install-recommends cmake && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY cpp/ ./cpp/
RUN cmake -S cpp -B build && cmake --build build --parallel

FROM python:3.11-slim
RUN apt-get update && apt-get install -y --no-install-recommends libstdc++6 && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=cpp-builder /app/build ./build
COPY . .
RUN pip install --no-cache-dir pandas numpy
