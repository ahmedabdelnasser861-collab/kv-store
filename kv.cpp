#include <iostream>
#include <string>
#include <fcntl.h>    // gives us open
#include <unistd.h>   // gives us write and close
#include <cstdio>     // gives us perror
#include <sstream>    // gives us istringstream

// Calculates a number (CRC-32) from the text.
unsigned int checksum(std::string text) {
    unsigned int crc = 0xFFFFFFFF;
    for (unsigned char c : text) {
        crc = crc ^ c;
        for (int i = 0; i < 8; i++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ 0xEDB88320;
            } else {
                crc = crc >> 1;
            }
        }
    }
    return ~crc;
}

// Adds one line at the end of data.log. Returns 0 if it worked, 1 if not.
int append_line(std::string text) {
    std::string line = std::to_string(checksum(text)) + " " + text + "\n";

    // 1. Open the file
    int fd = open("data.log", O_RDWR | O_CREAT | O_APPEND, 0644);
    if (fd == -1) {
        perror("open");
        return 1;
    }

    // 2. If the last line is broken, start a new line first
    char last = '\n';
    if (lseek(fd, -1, SEEK_END) != -1) {
        read(fd, &last, 1);
    }
    if (last != '\n') {
        line = "\n" + line;
    }

    // 3. Write the line
    ssize_t written = write(fd, line.data(), line.size());
    if (written == -1) {
        perror("write");
        close(fd);
        return 1;
    }

    // 4. Wait until the data is really on the disk
    if (fsync(fd) == -1) {
        perror("fsync");
        close(fd);
        return 1;
    }

    // 5. Close the file
    close(fd);
    return 0;
}
// Saves one key and value.
int set_value(std::string key, std::string value) {
    return append_line(key + "=" + value );
}

// Marks one key as deleted.
int del_value(std::string key) {
    return append_line("-" + key );
}

// Finds the value of one key.
int get_value(std::string key) {
    // 1. Open the file for reading
    int fd = open("data.log", O_RDONLY);
    if (fd == -1) {
        perror("open");
        return 1;
    }

    // 2. Read until the file ends
    std::string text;
    char buffer[4096];
    ssize_t count = read(fd, buffer, sizeof(buffer));
    while (count > 0) {
        text.append(buffer, count);
        count = read(fd, buffer, sizeof(buffer));
    }
    if (count == -1) {
        perror("read");
        close(fd);
        return 1;
    }
    close(fd);

    // 3. Look at every line and keep the last match
    std::istringstream lines(text);
    std::string line;
    std::string value;
    bool found = false;
    while (std::getline(lines, line)) {
        // Skip the line if its checksum is wrong
        size_t space = line.find(' ');
        if (space == std::string::npos) {
            continue;
        }
        std::string saved = line.substr(0, space);
        std::string content = line.substr(space + 1);
        if (std::to_string(checksum(content)) != saved) {
            continue;
        }
        line = content;

        size_t pos = line.find('=');
        if (pos != std::string::npos && line.substr(0, pos) == key) {
            value = line.substr(pos + 1);
            found = true;
        }
        if (line == "-" + key) {
            found = false;
        }
    }

    // 4. Show the answer
    if (!found) {
        std::cout << "not found\n";
        return 1;
    }
    std::cout << value << "\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc == 4 && std::string(argv[1]) == "set") {
        return set_value(argv[2], argv[3]);
    }
    if (argc == 3 && std::string(argv[1]) == "get") {
        return get_value(argv[2]);
    }
    if (argc == 3 && std::string(argv[1]) == "del") {
        return del_value(argv[2]);
    }

    std::cout << "usage: ./kv set <key> <value>\n";
    std::cout << "       ./kv get <key>\n";
    std::cout << "       ./kv del <key>\n";
    return 1;
}