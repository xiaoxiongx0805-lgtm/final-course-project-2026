// Windows 专项验收。单独构建本文件，勿重复链接 gui_main.cpp。
// 直接调用桌面入口所在翻译单元中的窗口类，不操作用户已打开的程序。
#ifdef _WIN32
#include "../src/gui_main.cpp"
#include <iostream>

namespace {
bool checkLayout(HWND window, int width) {
    if (!SetWindowPos(window, nullptr, 0, 0, px(width), px(600),
                      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE)) {
        return false;
    }
    RECT client{};
    GetClientRect(window, &client);
    MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
    std::vector<RECT> controls;
    for (int id : {IDC_SEARCH_EDIT, IDC_FILTER, IDC_SEARCH_BUTTON, ID_SET_QUERY_DATE,
                   IDC_QUERY_DATE, ID_FILE_OPEN, ID_FILE_SAVE, IDC_LIST, ID_ACTION_ADD,
                   ID_ACTION_EDIT, ID_ACTION_DELETE, ID_ACTION_BORROW, ID_ACTION_RETURN,
                   ID_ACTION_HISTORY, ID_ACTION_STATS, IDC_STATUS}) {
        RECT rect{};
        if (!GetWindowRect(GetDlgItem(window, id), &rect) || IsRectEmpty(&rect)
            || rect.left < client.left || rect.right > client.right
            || rect.top < client.top || rect.bottom > client.bottom) {
            std::cerr << "Outside client: " << id << '\n';
            return false;
        }
        for (const auto& other : controls) {
            RECT overlap{};
            if (IntersectRect(&overlap, &rect, &other)) {
                std::cerr << "Overlap: " << id << '\n';
                return false;
            }
        }
        controls.push_back(rect);
    }
    return true;
}
}

int main() {
    SetProcessDPIAware();
    INITCOMMONCONTROLSEX cc{sizeof(cc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    if (!InitCommonControlsEx(&cc)) {
        return 1;
    }
    for (int dpi : {96, 120}) {
        g_dpi = dpi;
        MainWindow app(GetModuleHandleW(nullptr), L"data/sample-v1.txt", false);
        if (!app.create(SW_HIDE)) {
            return 1;
        }
        HWND window = app.hwnd();
        HWND list = GetDlgItem(window, IDC_LIST);
        if (ListView_GetItemCount(list) != 4) {
            return 1;
        }
        for (int width : {1240, 980, 1120, 980}) {
            const bool ok = checkLayout(window, width);
            std::cout << dpi << " DPI, " << width << ": " << (ok ? "PASS" : "FAIL") << '\n';
            if (!ok) {
                return 1;
            }
        }
        SetDlgItemTextW(window, IDC_SEARCH_EDIT, L"A02");
        SendMessageW(window, WM_COMMAND, IDC_SEARCH_BUTTON, 0);
        if (ListView_GetItemCount(list) != 1) {
            return 1;
        }
        DestroyWindow(window);
    }
    return 0;
}
#endif
