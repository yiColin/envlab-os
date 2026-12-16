#include <sys/socket.h>
#include <cstdio>
#include <unistd.h>
#include <istream>
#include <sys/un.h>
#include <cstring>
#include <string>
#include <sstream>
#include <iomanip>
#include <chrono>
#include "temp/temperature_model.hpp"

int main() {
    TemperatureModel model;
    const auto started = std::chrono::steady_clock::now();
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(fd < 0){
        perror("socket");
        return -1;
    }

    const char* path = "/home/colin/projects/envlab-os/build/uds_probe.sock";
    sockaddr_un addr = {};
    addr.sun_family = AF_UNIX;
    if(path[0] == '\0' || sizeof(path) >= sizeof(addr.sun_path)){
        perror("path");
        close(fd);
        return -1;
    }
    strcpy(addr.sun_path, path);

    if(bind(fd, (sockaddr*)&addr, sizeof(addr)) < 0){
        perror("bind");
        close(fd);
        return -1;
    }

    std::printf("Listening path %s, fd %d\n", path , fd);

    if(listen(fd, 5) < 0){
        perror("listen");
        close(fd);
        if (unlink(path) == -1) std::perror("unlink");
        return -1;
    }

    int client_fd = accept(fd, nullptr, nullptr);
    if(client_fd < 0){
        perror("accept");
        close(fd);
        if (unlink(path) == -1) std::perror("unlink");
        return -1;
    }

    char buf[1024];
    int result = 0;
    char response[32];
    int len = 0;
    ssize_t received = recv(client_fd, buf, sizeof(buf), MSG_TRUNC);
    if(received < 0){
        perror("recv");
        close(fd);
        close(client_fd);
        if (unlink(path) == -1) std::perror("unlink");
        result = -1;
    }else if(received == 0){
        std::fprintf(stderr, "no request received; closing connection\n");
        result = -1;
    }else if (size_t(received) >= sizeof(buf)){
        std::fprintf(stderr, "request too large: received=%zd, limit=%zu\n",
                     received, sizeof(buf));
        result = -1;
    }else {
        // socket 数据不保证以空字符结尾，必须按有效长度构造。
        std::string request(buf, static_cast<std::size_t>(received));
        if (request == "GET_TEMP") {
            const auto elapsed_seconds = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - started).count();
            const long long steps = elapsed_seconds + 1;   // 见 §2.1 的 +1 约定
            for(auto i = steps; i > 0; i--){
                model.step();
            }


            len = std::snprintf(response, sizeof(response), "TEMP %.2f", model.current());
            if(len < 0 || static_cast<std::size_t>(len) >= sizeof(response)){
                fprintf(stderr, "response err");
                result = -1;
            }
        } else {
            len = std::snprintf(response, sizeof(response), "ERROR UNKNOWN_REQUEST");
        }

        if(result == 0){
            ssize_t sent = send(client_fd, response, static_cast<std::size_t>(len), MSG_NOSIGNAL);\
            if (sent < 0) {
                std::perror("send");
                result = -1;
            } else if (sent != len) {
                std::fprintf(stderr, "unexpected send length\n");
                result = -1;
            }
        }

    }

    close(client_fd);
    close(fd);
    if (unlink(path) == -1) std::perror("unlink");
    return result;
}
