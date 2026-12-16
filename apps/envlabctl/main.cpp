#include <sys/socket.h>   // socket, connect, send, recv
#include <sys/un.h>       // sockaddr_un
#include <unistd.h>       // close
#include <cstring>        // strlen, strerror
#include <cstdio>         // perror
#include <string>

int main(int argc, char* argv[]) {
    // ---- 参数解析：只接受 0 个或 1 个参数 ----
    if (argc > 2) {
        fprintf(stderr, "Too many argvs");
        return 1;
    }
    // 没传参数就用默认路径；传了就用 argv[1]
    const char* path = (argc == 2) ? argv[1] : "build/uds_probe.sock";

    // ---- 路径长度校验：sockaddr_un 里的 sun_path 只有约 108 字节 ----
    // 超长路径在 connect 时只会被静默截断（连到别的路径去！），所以必须提前自己拦
    // TODO if (strlen(path) 太长) 报错并 return 1
    // 提示：Day02 §3.1 服务端 bind 前做过一模一样的检查，可以对照
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(fd < 0){
        perror("socket");
        return 1;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if(path[0] == '\0' || std::strlen(path) >= sizeof(addr.sun_path)){
        fprintf(stderr, "path err");
        close(fd);
        return 1;
    }
    strcpy(addr.sun_path, path);

    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("connect"); close(fd); return 1;
    }

    const char request[] = "GET_TEMP";
    const ssize_t sent = send(fd, request, std::strlen(request), MSG_NOSIGNAL);
    if(sent < 0){
        fprintf(stderr, "send err"); close(fd); return 1;
    }

    char buf[128];
    const ssize_t n = recv(fd, buf, sizeof(buf), MSG_TRUNC);
    if(n <0 ){
        fprintf(stderr,"recv fail"); close(fd); return 1;
    }else if(n==0){
        fprintf(stderr,"server close"); close(fd); return 1;
    }else if(n > 128){
        fprintf(stderr, "too long"); close(fd); return 1;
    }
    // ---- 打印：按长度构造 string，别用 printf("%s") ----
    std::printf("%s\n", std::string(buf, n).c_str());
    // 为什么不直接 printf("%s", buf)：buf 里没有 '\0' 结尾的话会越界读（Day02 坑 4.4）
    return 0;

}