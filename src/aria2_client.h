#pragma once

#include <nlohmann/json.hpp>
#include <string>

// Chạy aria2c ở chế độ RPC và gọi nó qua JSON-RPC.
class Aria2Client {
public:
    Aria2Client();

    // Khởi động aria2c nền. Nó tự thoát khi app này thoát.
    bool Start();

    // Gọi một hàm RPC. Trả về false và ghi lỗi vào `error` nếu thất bại.
    bool Call(const std::string& method, nlohmann::json params,
              nlohmann::json& result, std::string& error) const;

private:
    int m_port = 16800;
    std::string m_secret;
};