// PageFault 创建于 2025.10.19
// 这个文件展示了最基本的客户端 HTTP 连接方法

#include <iostream>
#include <string>
#include <unistd.h>
#include <arpa/inet.h>
#include "http_codec.hpp"

int main()
{
    Http11RequestWriter request_writer_;
    Http11ResponseParser response_paser_;

    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);

    // IPv4 地址
    sockaddr_in addr{};
    addr.sin_family = AF_INET;      // IPv4
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(8080);    // port
    addr.sin_addr.s_addr = INADDR_ANY;  // TCP

    getchar();

    // 发起连接
    int connect_fd = connect(socket_fd, (struct sockaddr*)&addr, sizeof(addr));

    request_writer_.write_request_startline("GET", "/");
    request_writer_.write_keys("Host", "127.0.0.1");
    request_writer_.write_keys("Content-Length", "12");
    request_writer_.write_end();
    request_writer_.write_body("Hello World!");

    // 写数据
    write(socket_fd, request_writer_.get_buffer(), request_writer_.get_length());

    close(socket_fd);

    return 0;
}