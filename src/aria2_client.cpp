#include "aria2_client.h"

#include <curl/curl.h>
#include <wx/utils.h>

#include <random>

using nlohmann::json;

namespace {

size_t WriteToString(char* data, size_t size, size_t count, void* out)
{
    static_cast<std::string*>(out)->append(data, size * count);
    return size * count;
}

std::string RandomSecret()
{
    std::random_device rd;
    std::uniform_int_distribution<int> hex(0, 15);
    std::string s;
    for (int i = 0; i < 32; ++i)
        s += "0123456789abcdef"[hex(rd)];
    return s;
}

} // namespace

Aria2Client::Aria2Client() : m_secret(RandomSecret()) {}

bool Aria2Client::Start()
{
    const wxString command = wxString::Format(
        "aria2c --enable-rpc --rpc-listen-port=%d --rpc-secret=%s "
        "--stop-with-process=%lu --quiet=true",
        m_port, wxString::FromUTF8(m_secret.c_str()), wxGetProcessId());

    return wxExecute(command, wxEXEC_ASYNC) > 0;
}

bool Aria2Client::Call(const std::string& method, json params,
                       json& result, std::string& error) const
{
    // aria2 yêu cầu tham số đầu tiên luôn là "token:<secret>"
    params.insert(params.begin(), "token:" + m_secret);
    const std::string body = json{{"jsonrpc", "2.0"},
                                  {"id", "gui"},
                                  {"method", method},
                                  {"params", params}}.dump();
    const std::string url =
        "http://127.0.0.1:" + std::to_string(m_port) + "/jsonrpc";

    CURL* curl = curl_easy_init();
    if (!curl) {
        error = "curl_easy_init failed";
        return false;
    }

    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_NOPROXY, "*");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 1000L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteToString);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    const CURLcode code = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (code != CURLE_OK) {
        error = curl_easy_strerror(code);
        return false;
    }

    const json reply = json::parse(response, nullptr, false);
    if (!reply.is_object()) {
        error = "invalid JSON reply";
        return false;
    }
    if (reply.contains("error")) {
        error = reply["error"].value("message", "unknown RPC error");
        return false;
    }
    if (!reply.contains("result")) {
        error = "reply has no result";
        return false;
    }

    result = reply["result"];
    return true;
}