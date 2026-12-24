#include <wx/wx.h>

class MainFrame : public wxFrame {
public:
    MainFrame()
        : wxFrame(nullptr, wxID_ANY, "Aria2c GUI", wxDefaultPosition, wxSize(800, 500))
    {
        CreateStatusBar();
        SetStatusText(wxString::FromUTF8("Sẵn sàng"));
        Centre();
    }
};

class App : public wxApp {
public:
    bool OnInit() override
    {
        if (!wxApp::OnInit())
            return false;

        auto* frame = new MainFrame();
        frame->Show();
        return true;
    }
};

wxIMPLEMENT_APP(App);