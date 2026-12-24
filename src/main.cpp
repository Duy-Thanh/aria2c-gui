#include <wx/wx.h>
#include <curl/curl.h>

#include "aria2_client.h"

class MainFrame : public wxFrame {
public:
    MainFrame()
        : wxFrame(nullptr, wxID_ANY, "Aria2c GUI", wxDefaultPosition, wxSize(800, 500)),
          m_connectTimer(this)
    {
        CreateStatusBar();
        Centre();

        if (!m_aria2.Start()) {
            SetStatusText(wxString::FromUTF8("Không chạy được aria2c"));
            return;
        }

        SetStatusText(wxString::FromUTF8("Đang kết nối aria2c..."));
        Bind(wxEVT_TIMER, &MainFrame::OnConnectTimer, this, m_connectTimer.GetId());
        m_connectTimer.Start(200);
    }

private:
    // aria2c cần một chút thời gian để mở cổng RPC, nên thử lại vài lần.
    void OnConnectTimer(wxTimerEvent&)
    {
        nlohmann::json result;
        std::string error;

        if (m_aria2.Call("aria2.getVersion", nlohmann::json::array(), result, error)) {
            m_connectTimer.Stop();
            const std::string version = result.value("version", "?");
            SetStatusText(wxString::FromUTF8(("Đã kết nối aria2 " + version).c_str()));
        } else if (++m_attempts >= 25) {
            m_connectTimer.Stop();
            SetStatusText(wxString::FromUTF8(("Lỗi kết nối: " + error).c_str()));
        }
    }

    Aria2Client m_aria2;
    wxTimer m_connectTimer;
    int m_attempts = 0;
};

class App : public wxApp {
public:
    bool OnInit() override
    {
        if (!wxApp::OnInit())
            return false;

        curl_global_init(CURL_GLOBAL_DEFAULT);

        auto* frame = new MainFrame();
        frame->Show();
        return true;
    }

    int OnExit() override
    {
        curl_global_cleanup();
        return wxApp::OnExit();
    }
};

wxIMPLEMENT_APP(App);