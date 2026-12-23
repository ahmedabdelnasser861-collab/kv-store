# Linux workspace for the key-value store
FROM ubuntu:24.04
RUN apt-get update \
 && apt-get install -y --no-install-recommends g++ make cmake gdb strace nano \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /work
