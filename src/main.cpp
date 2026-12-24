#include <wx/wx.h>
#include <wx/stdpaths.h>
#include <curl/curl.h>

#include "aria2_client.h"

class MainFrame : public wxFrame {
public:
    MainFrame()
        : wxFrame(nullptr, wxID_ANY, "Aria2c GUI", wxDefaultPosition, wxSize(800, 500)),
          m_connectTimer(this)
    {
        CreateStatusBar();
        CreateControls();   // thêm dòng này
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
    void CreateControls()
    {
        auto* panel = new wxPanel(this);

        m_url = new wxTextCtrl(panel, wxID_ANY, "", wxDefaultPosition,
                               wxDefaultSize, wxTE_PROCESS_ENTER);
        m_url->SetHint(wxString::FromUTF8("Dán URL vào đây"));

        m_download = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Tải"));
        m_download->Disable(); // bật khi đã kết nối được aria2c

        auto* row = new wxBoxSizer(wxHORIZONTAL);
        row->Add(m_url, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
        row->Add(m_download, 0, wxALIGN_CENTER_VERTICAL);

        auto* root = new wxBoxSizer(wxVERTICAL);
        root->Add(row, 0, wxEXPAND | wxALL, 10);
        panel->SetSizer(root);

        m_download->Bind(wxEVT_BUTTON, &MainFrame::OnDownload, this);
        m_url->Bind(wxEVT_TEXT_ENTER, &MainFrame::OnDownload, this);
    }

    void OnDownload(wxCommandEvent&)
    {
        if (!m_download->IsEnabled())
            return;

        wxString url = m_url->GetValue();
        url.Trim(true).Trim(false);
        if (url.empty())
            return;

        wxString dir =
            wxStandardPaths::Get().GetUserDir(wxStandardPaths::Dir_Downloads);
        // Máy không cấu hình thư mục XDG thì wxWidgets trả về $HOME
        if (dir == wxGetHomeDir())
            dir += "/Downloads";

        // aria2.addUri nhận: [danh sách URL], {tuỳ chọn}
        const nlohmann::json params = {
            nlohmann::json::array({std::string(url.utf8_str())}),
            {{"dir", std::string(dir.utf8_str())},
             {"split", "16"},
             {"max-connection-per-server", "16"}}};

        nlohmann::json result;
        std::string error;

        if (m_aria2.Call("aria2.addUri", params, result, error)) {
            m_url->Clear();
            SetStatusText(wxString::FromUTF8("Đã thêm, đang tải vào ") + dir);
        } else {
            SetStatusText(wxString::FromUTF8(("Lỗi: " + error).c_str()));
        }
    }

    // aria2c cần một chút thời gian để mở cổng RPC, nên thử lại vài lần.
    void OnConnectTimer(wxTimerEvent&)
    {
        nlohmann::json result;
        std::string error;

        if (m_aria2.Call("aria2.getVersion", nlohmann::json::array(), result, error)) {
            m_connectTimer.Stop();
            m_download->Enable();   // thêm dòng này
            const std::string version = result.value("version", "?");
            SetStatusText(wxString::FromUTF8(("Đã kết nối aria2 " + version).c_str()));
        } else if (++m_attempts >= 25) {
            m_connectTimer.Stop();
            SetStatusText(wxString::FromUTF8(("Lỗi kết nối: " + error).c_str()));
        }
    }

    Aria2Client m_aria2;
    wxTextCtrl* m_url = nullptr;
    wxButton* m_download = nullptr;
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