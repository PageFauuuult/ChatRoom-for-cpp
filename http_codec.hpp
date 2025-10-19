// PageFault 创建于 2025.10.17
// 这个文件实现了 HTTP 报文的编解码器模块

#include <iostream>
#include <string>
#include <unordered_map>
#include <cassert>

// HTTP/1.1 头部解析器
class Http11HeaderParser{
    // TCP 请求报文示例：
    // GET /index.html HTTP/1.1\r\n
    // Host: 127.0.0.1\r\n
    // Content-Length: 13\r\n
    // \r\n
    // Hello, world!
private:
    std::string header_;        // 头部完整数据
    std::string startline_;     // 起始行
    std::unordered_map<std::string, std::string> keys_;   // 头部键值对
    std::string body_;          // 正文
    bool header_finished_;      // 头部解析是否完成

public:
    Http11HeaderParser() : header_finished_(false) {}
    // 头部是否解析完成
    [[nodiscard]] bool isHeaderFinished() {
        return header_finished_;
    }
    // 清空状态
    void clear() {
        header_.clear();
        startline_.clear();
        keys_.clear();
        body_.clear();
        header_finished_ = false;
    }
    // 返回头部解析器存储的数据流
    const std::string& get_header() {
        return header_;
    }
    // 返回起始行
    const std::string& get_startline() {
        return startline_;
    }
    // 返回头部键值对
    const std::unordered_map<std::string, std::string>& get_keys() {
        return keys_;
    }
    // 返回头部解析器超量读取的正文
    std::string get_body() {
        return std::move(body_);
    }
    // 把 socket 接收到的数据流追加到头部解析器
    void push_chunk(const char* chunk){
        assert(!header_finished_);

        // size_t 是编译器根据平台定义的一个无符号整形，大小与该平台的指针能表示的最大内存空间有关
        // 在 64 位平台上，一般是 unsigned long long 或 unsigned long
        size_t old_size = header_.size();

        // 为了避免结束标志 \r\n\r\n 被分成两个包发送，要从前一个包的倒数第四个字符开始检查
        // 如果前一个包的数据只有不到 4 个字符，则全都检查
        if (old_size < 4)
            old_size = 0;
        else old_size -= 4;

        // 追加数据流
        header_.append(chunk);

        // 检查是否存在结束标志
        size_t end_mark = header_.find("\r\n\r\n", old_size);

        // std::string::npos 是 std::string 里的一个特殊的常量值
        // static const size_t npos = -1;
        // 由于这是无符号整型，-1 会转换成该类型的最大值
        // 即 npos 表示该平台下 string 的最大可能下标值，但该值专门表示无效位置
        // 当 find 等函数找不到目标时会返回 npos
        if (end_mark != std::string::npos) {
            // 如果发现结束标志，截取头部，并保留超量读取的正文部分
            header_finished_ = true;
            body_ = header_.substr(end_mark+4);
            header_.resize(end_mark);   // 截取头部
            extract_header();
            // 头部解析已完成
            header_finished_ = true;
        }
    }
private:
    // 从头部数据流中提取起始行和键值对
    void extract_header(){
        // std::string_view 是 C++17 引入的一个轻量级“字符串视图”类
        // 它避免了拷贝（即使是string&，如果调用者传递一个字面量，则还是需要生成一个临时对象）
        // 可以绑定多种字符串来源（string、char[]、字符串字面量、string::substr()的结果）
        std::string_view header = header_;

        // 提取起始行
        size_t pos = header.find("\r\n", 0);
        startline_ = std::string(header.substr(0, pos));

        // 逐行提取头部键值对
        while(pos != std::string::npos) {
            // 跳过上一行末尾
            pos += 2;
            // 本行末尾
            size_t next_pos = header.find("\r\n", pos);
            // 切下这一行
            std::string_view line;
            if (next_pos != std::string::npos)
                line = header.substr(pos, next_pos-pos);
            // 分隔符位置（冒号后有个空格）
            size_t colon = line.find(": ", pos);
            // 存储键值对
            if (colon != std::string::npos) {
                std::string key = std::string(line.substr(0, colon-1));
                std::string value = std::string(line.substr(colon+2));
                // key 统一转成小写，保证大小写不敏感
                for (char& c : key)
                    if (c >= 'A' && c<='Z')
                        c += 'a' - 'A';
                // 经典 C++ 的写法（已过时）：keys_[key] = value;
                // C++17 以后的写法：
                keys_.insert_or_assign(std::move(key), std::move(value));
            }
            // 下一行
            pos = next_pos;
        }
    }
};

// HTTP/1.1 报文解析器
class Http11BaseParser{
protected:
    // 头部解析器
    Http11HeaderParser headerParser_;
    // 从头部键值对中读取到的正文长度
    size_t content_length_;
    // 已接收的正文长度
    size_t accumulated_length_;
    // 正文
    std::string body_;
    // 报文解析是否已完成
    bool parse_finished;

public:
    Http11BaseParser() : parse_finished(false) {}
    // 是否已接收完头部
    [[nodiscard]] bool isHeaderFinished() {
        return headerParser_.isHeaderFinished();
    }
    // 是否已经完成报文解析
    [[nodiscard]] bool isParseFinished() {
        return parse_finished;
    }
    // 清空状态
    void clear() {
        headerParser_.clear();
        content_length_ = std::string::npos;
        accumulated_length_ = std::string::npos;
        body_.clear();
        parse_finished = false;
    }
    // 返回正文
    const std::string& get_body() {
        return body_;
    }
    // 返回完整的头部数据
    const std::string& get_header() {
        return headerParser_.get_header();
    }
    // 返回起始行
    const std::string& get_startline() {
        return headerParser_.get_startline();
    }
    // 返回头部键值对
    const std::unordered_map<std::string, std::string>& get_keys() {
        return headerParser_.get_keys();
    }
    // 向解析器中追加数据流
    void push_chunk(const char* chunk) {
        assert(!parse_finished);

        // 先把数据流推入头部解析器
        if (!headerParser_.isHeaderFinished()) {
            headerParser_.push_chunk(chunk);
            // 如果头部已经解析完成，保存正文
            if (headerParser_.isHeaderFinished()) {
                // headerParser 的 get_body() 是移动语义
                // 所以要先get到basePaser的body_里
                body_ = headerParser_.get_body();
                content_length_ = get_content_length();
                accumulated_length_ = body_.size();
                if (accumulated_length_ >= content_length_)
                    parse_finished = true;
            }
        }
        else {
            // 如果头部已经解析完了，就直接追加数据流
            body_.append(chunk);
            accumulated_length_ += body_.size();
            if (accumulated_length_ >= content_length_)
                parse_finished = true;
        }
    }
private:
    // 获取头部键值对中给出的正文长度
    size_t get_content_length() {
        auto& key = headerParser_.get_keys();
        auto content_length = key.find("Content-Length");
        if (content_length == key.end())
            return 0;
        else
            return std::stoi(content_length->second);
    }
};

// HTTP/1.1 请求报文解析器
class Http11RequestParser : public Http11BaseParser{
public:
    // 返回请求方法
    std::string method() {
        // 请求方法是请求报文起始行第一个字段
        std::string startline = headerParser_.get_startline();
        size_t pos = startline.find(" ");
        if (pos == std::string::npos)
            return "";
        return startline.substr(0, pos);
    }
    // 返回请求 url
    std::string url() {
        // url 是请求报文起始行第二个字段
        std::string startline = headerParser_.get_startline();
        size_t pos = startline.find(" ");
        if (pos == std::string::npos)
            return "";
        size_t pos2 = startline.find(" ", pos+1);
        if (pos2 == std::string::npos)
            return "";
        return startline.substr(pos+1, pos2-pos);
    }
};

// HTTP/1.1 响应报文解析器
class Http11ResponseParser : public Http11BaseParser{
public:
    int status() {
        // 状态码是响应报文起始行的第二个字段
        std::string startline = headerParser_.get_startline();
        size_t pos = startline.find(" ");
        if (pos == std::string::npos)
            return -1;
        size_t pos2 = startline.find(" ", pos+1);
        if (pos2 == std::string::npos)
            return -1;
        return std::stoi(startline.substr(pos+1, pos2-pos));
    }
};

// HTTP/1.1 头部编码器
class Http11HeaderWriter {
private:
    std::string header_buffer_;    // 头部数据
    bool startline_writed_;
    bool keys_writed_;
    bool header_writed;
public:
    Http11HeaderWriter() {
        startline_writed_ = false;
        keys_writed_ = false;
        header_writed = false;
    }
    // 清空状态
    void clear() {
        header_buffer_.clear();
    }
    // 返回报文头部数据
    const std::string& get_header() {
        return header_buffer_;
    }
    // 添加起始行
    void write_startline(const std::string& first,
                         const std::string& second,
                         const std::string& third) {
        assert(!startline_writed_);      // 不可重复添加起始行
        header_buffer_.append(first);
        header_buffer_.append(" ");
        header_buffer_.append(second);
        header_buffer_.append(" ");
        header_buffer_.append(third);
        startline_writed_ = true;
    }
    // 添加头部键值对
    void write_keys(const std::string& key, const std::string& value) {
        assert(startline_writed_);
        header_buffer_.append("\r\n");
        header_buffer_.append(key);
        header_buffer_.append(": ");
        header_buffer_.append(value);
        keys_writed_ = true;
    }
    // 添加结束符号
    void write_end() {
        assert(keys_writed_);
        header_buffer_.append("\r\n\r\n");
        header_writed = true;
    }
    // 头部是否编码完成
    bool isHeaderFinished() {
        return header_writed;
    }
};

// HTTP/1.1 报文编码器
class Http11BaseWriter {
private:
    Http11HeaderWriter header_writer_;
    std::string buffer_;    // 报文数据
public:
    // 清空状态
    void clear() {
        header_writer_.clear();
        buffer_.clear();
    }
    // 返回报文头部
    const char* get_header_buffer() {
        return header_writer_.get_header().data();
    }
    // 返回完整报文
    const char* get_buffer() {
        return buffer_.data();
    }
    // 返回报文长度
    size_t get_length() {
        return buffer_.size();
    }
    // 添加起始行
    void write_startline(const std::string& first,
                         const std::string& second,
                         const std::string& third) {
        header_writer_.write_startline(first, second, third);
    }
    // 添加头部键值对
    void write_keys(const std::string& key, const std::string& value) {
        header_writer_.write_keys(key, value);
    }
    // 添加结束符号,并将头部编辑器保存的数据写入报文编辑器
    void write_end() {
        header_writer_.write_end();
        buffer_ = header_writer_.get_header();
    }
    // 写入正文
    void write_body(const std::string& body) {
        assert(header_writer_.isHeaderFinished());
        buffer_.append(body);
    }
};

// HTTP/1.1 请求报文编码器
class Http11RequestWriter : public Http11BaseWriter{
public:
    // 编写请求报文起始行
    void write_request_startline(const std::string& method,
                                 const std::string& url) {
        write_startline(method, url, "HTTP/1.1");
    }
};

// HTTP/1.1 响应报文编码器
class Http11ResponseWriter : public Http11BaseWriter{
public:
    // 编写响应报文起始行
    void write_response_startline(int status) {
        write_startline("HTTP/1.1", std::to_string(status), "OK");
    }
};