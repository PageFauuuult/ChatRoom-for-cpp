// PageFault 创建于 2025.10.16
// 这个文件展示了最基本的服务端 HTTP 连接方法

#include <iostream>
#include <string>
#include <unistd.h>
#include <arpa/inet.h>
#include "http_codec.hpp"

int main()
{
    Http11RequestParser request_parser_;
    Http11ResponseWriter response_writer_;

    // 创建一个套接字
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    // IPv4 地址
    sockaddr_in addr{};
    addr.sin_family = AF_INET;      // IPv4
    // 仅监听本地回环
    // (sockaddr_in 默认设定为指向本机所有网卡)
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(8080);    // port
    addr.sin_addr.s_addr = INADDR_ANY;  // TCP

    // 将套接字与服务器地址绑定
    bind(server_fd, (sockaddr*)&addr, sizeof(addr));

    // 将套接字切换至主动监听
    listen(server_fd, 5);

    std::cout<<"Server now listening on port 8080..."<<std::endl;

    while(true) {
        // 存放客户端地址
        sockaddr_in client{};
        socklen_t client_len = sizeof(client);

        // 接受客户端连接，返回与客户端通信的套接字
        int client_fd = accept(server_fd, (sockaddr*)&client, &client_len);

        // 缓冲区
        char buffer[1024];
        // 从通信套接字中读取数据流
        int n = read(client_fd, buffer, sizeof(buffer)-1);
        if (n>0)
            buffer[n] = '\0';
        // 解析报文
        request_parser_.push_chunk(buffer);

        std::cout<<"Client: "<<request_parser_.get_body()<<std::endl;

        response_writer_.write_response_startline(200);
        response_writer_.write_keys("Host", "127.0.0.1");
        response_writer_.write_keys("Content-Length", "12");
        response_writer_.write_end();
        response_writer_.write_body("Hello World!");

        // 关闭通信套接字
        close(client_fd);
    }

    // 关闭服务器套接字
    close(server_fd);

    return 0;
}