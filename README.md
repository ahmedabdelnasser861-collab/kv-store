# Crash-Safe Key-Value Store

A small command-line database in C++ for Linux.
It keeps its data safe even if a write is interrupted.

## Commands

```
./kv set name ahmed
./kv get name
./kv del name
```

## How it works

- Every change is added to the end of `data.log`. Old lines are never changed.
- Each line starts with a CRC-32 checksum. `get` skips lines with a wrong checksum.
- If the last line is broken, the next write starts on a new line.
- `fsync` is called after every write, before the program reports success.

## Build and test

```
docker build -t kv-linux .
docker run --rm -it -v "$PWD":/work kv-linux
g++ -std=c++20 -Wall -Wextra kv.cpp -o kv
bash test.sh
```

## Limits

- Keys cannot contain `=`, and keys and values cannot contain a new line.
- `get` reads the whole file, so it gets slower as the file grows.
- It is not made for several programs writing at the same time.
- `fsync` runs after every single write. This is safe but slow when saving many values.

## What I learned
- `write` gives the data to Linux, which keeps it in memory (the page cache) first.
- `fsync` moves the data from the cache to the disk and waits until it is done.
- A checksum is calculated from the text of each line. If characters are missing or changed, the number is different, so the program skips that line.
- `get` reads all lines and uses the last correct value for the key.