// Win32 桌面入口：主窗口、表单校验和核心业务模块集成。
// 与控制台共用 include/equipment/project_api.hpp，不在界面层复制业务规则。
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#include "equipment/project_api.hpp"

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cwchar>
#include <ctime>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace {

using equipment::CategoryCount;
using equipment::Equipment;
using equipment::EquipmentNode;
using equipment::EquipmentRow;
using equipment::Error;
using equipment::Loan;
using equipment::LoanNode;
using equipment::ProjectData;
using equipment::Result;
using equipment::SortKey;
using equipment::SortOrder;
using equipment::Status;
using equipment::StatusFilter;

constexpr wchar_t kMainClass[] = L"EquipmentLoanMainWindow";
constexpr wchar_t kFormClass[] = L"EquipmentLoanFormDialog";
constexpr wchar_t kListClass[] = L"EquipmentLoanListDialog";
constexpr UINT_PTR kMenuFileOpen = 2001;

enum ControlId : WORD {
    IDC_SEARCH_EDIT = 1001,
    IDC_FILTER,
    IDC_LIST,
    IDC_QUERY_DATE,
    IDC_STATUS,
    IDC_SEARCH_BUTTON,
    ID_ACTION_ADD = 3001,
    ID_ACTION_EDIT,
    ID_ACTION_DELETE,
    ID_ACTION_REFRESH,
    ID_ACTION_BORROW,
    ID_ACTION_RETURN,
    ID_ACTION_HISTORY,
    ID_ACTION_STATS,
    ID_FILE_OPEN = 4001,
    ID_FILE_SAVE,
    ID_FILE_EXIT,
    ID_SORT_ID_ASC = 4101,
    ID_SORT_ID_DESC,
    ID_SORT_NAME_ASC,
    ID_SORT_NAME_DESC,
    ID_SORT_CATEGORY_ASC,
    ID_SORT_CATEGORY_DESC,
    ID_SET_QUERY_DATE
};

int g_dpi = 96;

int px(int logical) {
    return MulDiv(logical, g_dpi, 96);
}

HFONT makeFont(int pointSize, bool bold = false) {
    return CreateFontW(-MulDiv(pointSize, g_dpi, 72), 0, 0, 0,
                       bold ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                       L"Microsoft YaHei UI");
}

std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return std::wstring();
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                         nullptr, 0);
    if (size <= 0) {
        return std::wstring();
    }
    std::wstring out(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), size);
    return out;
}

std::string narrow(const std::wstring& text) {
    if (text.empty()) {
        return std::string();
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                         nullptr, 0, nullptr, nullptr);
    if (size <= 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), size,
                        nullptr, nullptr);
    return out;
}

std::wstring trim(const std::wstring& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && (text[begin] == L' ' || text[begin] == L'\t')) {
        ++begin;
    }
    while (end > begin && (text[end - 1] == L' ' || text[end - 1] == L'\t')) {
        --end;
    }
    return text.substr(begin, end - begin);
}

std::wstring getText(HWND control) {
    const int length = GetWindowTextLengthW(control);
    if (length <= 0) {
        return std::wstring();
    }
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    const int copied = GetWindowTextW(control, text.data(), length + 1);
    text.resize(copied > 0 ? static_cast<std::size_t>(copied) : 0);
    return text;
}

std::wstring formatDate(const std::tm& value) {
    wchar_t buffer[16] = {};
    std::swprintf(buffer, 16, L"%04d-%02d-%02d", value.tm_year + 1900, value.tm_mon + 1,
                  value.tm_mday);
    return buffer;
}

std::wstring dateOffset(int days) {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        return std::wstring();
    }
    std::tm shifted = *local;
    shifted.tm_mday += days;
    shifted.tm_isdst = -1;
    const std::time_t adjusted = std::mktime(&shifted);
    const std::tm* normalized = std::localtime(&adjusted);
    return normalized == nullptr ? std::wstring() : formatDate(*normalized);
}

std::wstring statusText(Status status) {
    switch (status) {
        case Status::Available:
            return L"在库";
        case Status::Borrowed:
            return L"借出中";
        case Status::Overdue:
            return L"已逾期";
    }
    return L"未知";
}

std::wstring errorMessage(Error error, unsigned int line) {
    switch (error) {
        case Error::None:
            return L"成功";
        case Error::InvalidField:
            return L"输入不合法：请检查编号（1~16 位大写字母/数字/连字符）、名称、类别或借用人代号。";
        case Error::InvalidDate:
            return L"日期不合法，或日期先后顺序不对（应为 YYYY-MM-DD，且应还不早于借出）。";
        case Error::DuplicateId:
            return L"编号已存在，不能重复新增。";
        case Error::EquipmentNotFound:
            return L"器材不存在。";
        case Error::AlreadyBorrowed:
            return L"该器材已借出，不能重复借出。";
        case Error::NotBorrowed:
            return L"该器材当前没有未归还记录（可能已经归还）。";
        case Error::HasLoanHistory:
            return L"该器材有借用记录，不能删除。";
        case Error::FileOpenFailed:
            return L"文件打开失败。";
        case Error::FileReadFailed:
            return L"文件读取失败。";
        case Error::InvalidFileFormat:
            return L"文件格式错误，第 " + std::to_wstring(line) + L" 行。";
        case Error::FileWriteFailed:
            return L"文件保存失败，原文件未改变。";
    }
    return L"未知错误。";
}

int countEquipmentData(const ProjectData& data) {
    int count = 0;
    for (const EquipmentNode* node = data.equipmentHead; node != nullptr; node = node->next) {
        ++count;
    }
    return count;
}

int countLoansData(const ProjectData& data) {
    int count = 0;
    for (const LoanNode* node = data.loanHead; node != nullptr; node = node->next) {
        ++count;
    }
    return count;
}

void setControlFont(HWND control, HFONT font) {
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
}

void centerPopup(HWND popup, HWND owner) {
    RECT own = {};
    RECT target = {};
    GetWindowRect(popup, &target);
    if (owner != nullptr && IsWindow(owner)) {
        GetWindowRect(owner, &own);
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &own, 0);
    }
    const int width = target.right - target.left;
    const int height = target.bottom - target.top;
    const int x = own.left + ((own.right - own.left) - width) / 2;
    const int y = own.top + ((own.bottom - own.top) - height) / 2;
    SetWindowPos(popup, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

// ---------------------------------------------------------------------------
// 通用模态表单：标题 + 若干单行字段（可只读）+ 确定/取消。
// ---------------------------------------------------------------------------

struct FormSpec {
    std::wstring title;
    std::vector<std::wstring> labels;
    std::vector<std::wstring> values;
    std::vector<bool> readOnly;
};

struct FormState {
    HWND hwnd = nullptr;
    HWND owner = nullptr;
    HFONT font = nullptr;
    FormSpec* spec = nullptr;
    std::vector<HWND> edits;
    bool accepted = false;
    int clientWidth = 0;
};

LRESULT CALLBACK formDialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

bool registerFormClass(HINSTANCE instance) {
    static bool registered = false;
    if (registered) {
        return true;
    }
    WNDCLASSEXW cls = {};
    cls.cbSize = sizeof(cls);
    cls.style = CS_HREDRAW | CS_VREDRAW;
    cls.lpfnWndProc = formDialogProc;
    cls.hInstance = instance;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    cls.lpszClassName = kFormClass;
    registered = RegisterClassExW(&cls) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
    return registered;
}

LRESULT CALLBACK formDialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    FormState* state = reinterpret_cast<FormState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = static_cast<FormState*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        state->hwnd = hwnd;
        return TRUE;
    }
    if (state == nullptr) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    switch (message) {
        case WM_CREATE: {
            SetWindowTextW(hwnd, state->spec->title.c_str());
            RECT client = {};
            GetClientRect(hwnd, &client);
            state->clientWidth = client.right - client.left;
            const int left = px(22);
            const int top = px(20);
            const int labelWidth = px(186);
            const int editLeft = left + labelWidth;
            const int editWidth = state->clientWidth - editLeft - px(24);
            const int rowHeight = px(34);
            const int fieldCount = static_cast<int>(state->spec->labels.size());
            for (int i = 0; i < fieldCount; ++i) {
                HWND label = CreateWindowExW(0, L"STATIC", state->spec->labels[i].c_str(),
                                             WS_CHILD | WS_VISIBLE, left, top + i * rowHeight + px(4),
                                             labelWidth - px(8), px(24), hwnd, nullptr,
                                             reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE)),
                                             nullptr);
                setControlFont(label, state->font);
                const bool readOnly = i < static_cast<int>(state->spec->readOnly.size())
                                      && state->spec->readOnly[static_cast<std::size_t>(i)];
                const DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL
                                    | (readOnly ? ES_READONLY : 0);
                HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                                            state->spec->values[static_cast<std::size_t>(i)].c_str(),
                                            style, editLeft, top + i * rowHeight, editWidth, px(28), hwnd,
                                            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SEARCH_EDIT + 20 + i)),
                                            reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE)),
                                            nullptr);
                setControlFont(edit, state->font);
                state->edits.push_back(edit);
            }
            const int buttonTop = top + fieldCount * rowHeight + px(12);
            const int buttonWidth = px(88);
            const int buttonHeight = px(32);
            const int cancelLeft = state->clientWidth - px(22) - buttonWidth;
            const int okLeft = cancelLeft - px(10) - buttonWidth;
            HWND ok = CreateWindowExW(0, L"BUTTON", L"确定",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, okLeft, buttonTop,
                                      buttonWidth, buttonHeight, hwnd, reinterpret_cast<HMENU>(IDOK),
                                      reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE)),
                                      nullptr);
            HWND cancel = CreateWindowExW(0, L"BUTTON", L"取消",
                                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, cancelLeft, buttonTop,
                                          buttonWidth, buttonHeight, hwnd, reinterpret_cast<HMENU>(IDCANCEL),
                                          reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE)),
                                          nullptr);
            setControlFont(ok, state->font);
            setControlFont(cancel, state->font);
            for (std::size_t i = 0; i < state->edits.size(); ++i) {
                const bool readOnly = i < state->spec->readOnly.size() && state->spec->readOnly[i];
                if (!readOnly) {
                    SetFocus(state->edits[i]);
                    SendMessageW(state->edits[i], EM_SETSEL, 0, -1);
                    break;
                }
            }
            return 0;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wParam);
            if (id == IDOK) {
                for (std::size_t i = 0; i < state->edits.size(); ++i) {
                    state->spec->values[i] = getText(state->edits[i]);
                }
                state->accepted = true;
                DestroyWindow(hwnd);
                return 0;
            }
            if (id == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CTLCOLORSTATIC: {
            HDC dc = reinterpret_cast<HDC>(wParam);
            SetBkColor(dc, GetSysColor(COLOR_WINDOW));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_NCDESTROY:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

bool showFormDialog(HWND owner, FormSpec& spec) {
    HINSTANCE instance = GetModuleHandleW(nullptr);
    if (!registerFormClass(instance)) {
        return false;
    }
    FormState state;
    state.owner = owner;
    state.spec = &spec;
    state.font = makeFont(10);
    const int clientWidth = px(500);
    const int clientHeight = px(20) + static_cast<int>(spec.labels.size()) * px(34) + px(66);
    RECT frame = {0, 0, clientWidth, clientHeight};
    const DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    AdjustWindowRectEx(&frame, style, FALSE, WS_EX_DLGMODALFRAME);
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, kFormClass, spec.title.c_str(), style,
                                CW_USEDEFAULT, CW_USEDEFAULT, frame.right - frame.left,
                                frame.bottom - frame.top, owner, nullptr, instance, &state);
    if (hwnd == nullptr) {
        DeleteObject(state.font);
        return false;
    }
    centerPopup(hwnd, owner);
    EnableWindow(owner, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);

    MSG msg = {};
    while (IsWindow(hwnd)) {
        const BOOL received = GetMessageW(&msg, nullptr, 0, 0);
        if (received <= 0) {
            if (received == 0) {
                PostQuitMessage(static_cast<int>(msg.wParam));
            }
            break;
        }
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(owner, TRUE);
    SetForegroundWindow(owner);
    DeleteObject(state.font);
    return state.accepted;
}

// ---------------------------------------------------------------------------
// 只读列表对话框：用于借用历史和分类统计。
// ---------------------------------------------------------------------------

struct ListSpec {
    std::wstring title;
    std::vector<std::wstring> columns;
    std::vector<std::vector<std::wstring>> rows;
    std::vector<int> widths;
};

struct ListState {
    HWND hwnd = nullptr;
    HWND list = nullptr;
    HWND close = nullptr;
    HFONT font = nullptr;
    ListSpec* spec = nullptr;
};

LRESULT CALLBACK listDialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

bool registerListClass(HINSTANCE instance) {
    static bool registered = false;
    if (registered) {
        return true;
    }
    WNDCLASSEXW cls = {};
    cls.cbSize = sizeof(cls);
    cls.style = CS_HREDRAW | CS_VREDRAW;
    cls.lpfnWndProc = listDialogProc;
    cls.hInstance = instance;
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    cls.lpszClassName = kListClass;
    registered = RegisterClassExW(&cls) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
    return registered;
}

void layoutListDialog(ListState* state, int width, int height) {
    const int margin = px(16);
    const int buttonWidth = px(96);
    const int buttonHeight = px(32);
    const int buttonTop = height - margin - buttonHeight;
    MoveWindow(state->list, margin, margin, width - 2 * margin,
               height - 3 * margin - buttonHeight, TRUE);
    MoveWindow(state->close, width - margin - buttonWidth, buttonTop, buttonWidth, buttonHeight, TRUE);
}

LRESULT CALLBACK listDialogProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    ListState* state = reinterpret_cast<ListState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = static_cast<ListState*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        state->hwnd = hwnd;
        return TRUE;
    }
    if (state == nullptr) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    switch (message) {
        case WM_CREATE: {
            SetWindowTextW(hwnd, state->spec->title.c_str());
            RECT client = {};
            GetClientRect(hwnd, &client);
            const HINSTANCE instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));
            state->list = CreateWindowExW(0, WC_LISTVIEWW, L"",
                                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | LVS_REPORT
                                              | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                          0, 0, 0, 0, hwnd,
                                          reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LIST)), instance, nullptr);
            setControlFont(state->list, state->font);
            ListView_SetExtendedListViewStyle(state->list,
                                              LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
            const int columnCount = static_cast<int>(state->spec->columns.size());
            const int usable = client.right - px(32);
            int assigned = 0;
            for (int i = 0; i < columnCount; ++i) {
                const int width = i < static_cast<int>(state->spec->widths.size())
                                      ? px(state->spec->widths[static_cast<std::size_t>(i)])
                                      : usable / (columnCount > 0 ? columnCount : 1);
                assigned += width;
                LVCOLUMNW column = {};
                column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
                column.fmt = LVCFMT_LEFT;
                column.cx = width;
                column.pszText = const_cast<LPWSTR>(state->spec->columns[static_cast<std::size_t>(i)].c_str());
                ListView_InsertColumn(state->list, i, &column);
            }
            if (columnCount > 0 && assigned < usable) {
                const int lastWidth = ListView_GetColumnWidth(state->list, static_cast<int>(columnCount) - 1);
                ListView_SetColumnWidth(state->list, static_cast<int>(columnCount) - 1,
                                        lastWidth + usable - assigned);
            }
            for (std::size_t rowIndex = 0; rowIndex < state->spec->rows.size(); ++rowIndex) {
                const std::vector<std::wstring>& row = state->spec->rows[rowIndex];
                if (row.empty()) {
                    continue;
                }
                LVITEMW item = {};
                item.mask = LVIF_TEXT;
                item.iItem = static_cast<int>(rowIndex);
                item.pszText = const_cast<LPWSTR>(row[0].c_str());
                ListView_InsertItem(state->list, &item);
                for (int col = 1; col < columnCount && col < static_cast<int>(row.size()); ++col) {
                    ListView_SetItemText(state->list, static_cast<int>(rowIndex), col,
                                         const_cast<LPWSTR>(row[static_cast<std::size_t>(col)].c_str()));
                }
            }
            state->close = CreateWindowExW(0, L"BUTTON", L"关闭",
                                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                           0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDCANCEL), instance, nullptr);
            setControlFont(state->close, state->font);
            layoutListDialog(state, client.right - client.left, client.bottom - client.top);
            SetFocus(state->close);
            return 0;
        }
        case WM_SIZE:
            layoutListDialog(state, LOWORD(lParam), HIWORD(lParam));
            return 0;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_NCDESTROY:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void showListDialog(HWND owner, ListSpec& spec) {
    HINSTANCE instance = GetModuleHandleW(nullptr);
    if (!registerListClass(instance)) {
        return;
    }
    ListState state;
    state.spec = &spec;
    state.font = makeFont(10);
    const int clientWidth = px(740);
    const int clientHeight = px(450);
    RECT frame = {0, 0, clientWidth, clientHeight};
    const DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN | WS_THICKFRAME;
    AdjustWindowRectEx(&frame, style, FALSE, WS_EX_DLGMODALFRAME);
    HWND hwnd = CreateWindowExW(WS_EX_DLGMODALFRAME, kListClass, spec.title.c_str(), style,
                                CW_USEDEFAULT, CW_USEDEFAULT, frame.right - frame.left,
                                frame.bottom - frame.top, owner, nullptr, instance, &state);
    if (hwnd == nullptr) {
        DeleteObject(state.font);
        return;
    }
    centerPopup(hwnd, owner);
    EnableWindow(owner, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);

    MSG msg = {};
    while (IsWindow(hwnd)) {
        const BOOL received = GetMessageW(&msg, nullptr, 0, 0);
        if (received <= 0) {
            if (received == 0) {
                PostQuitMessage(static_cast<int>(msg.wParam));
            }
            break;
        }
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(owner, TRUE);
    SetForegroundWindow(owner);
    DeleteObject(state.font);
}

// ---------------------------------------------------------------------------
// 主窗口
// ---------------------------------------------------------------------------

class MainWindow {
public:
    MainWindow(HINSTANCE instance, std::wstring initialPath, bool initialFromArgument)
        : instance_(instance), initialPath_(std::move(initialPath)),
          initialFromArgument_(initialFromArgument) {}

    bool create(int nCmdShow);
    HWND hwnd() const { return hwnd_; }
    HACCEL accelerator() const { return accelerator_; }

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    bool handleMessage(UINT message, WPARAM wParam, LPARAM lParam, LRESULT& result);

    void createMenus();
    void createControls();
    void layoutControls(int width, int height);
    void updateTitle();
    void updateDateLabel();
    void refresh(const std::wstring& keepId = std::wstring(), bool reportEmpty = true);
    void updateActions();
    void setStatus(const std::wstring& text);
    const EquipmentRow* selectedRow() const;
    bool ensureLoaded();

    bool loadPath(const std::filesystem::path& path, bool announceError);
    bool saveCurrent();
    void openFileDialog();
    void attemptClose();
    void promptAdd();
    void promptEdit();
    void promptDelete();
    void promptBorrow();
    void promptReturn();
    void showHistory();
    void showStatistics();
    void promptQueryDate();
    void sortBy(SortKey key, SortOrder order, const wchar_t* label);

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    HFONT font_ = nullptr;
    HACCEL accelerator_ = nullptr;
    HWND searchEdit_ = nullptr;
    HWND filterCombo_ = nullptr;
    HWND searchLabel_ = nullptr;
    HWND searchButton_ = nullptr;
    HWND dateButton_ = nullptr;
    HWND list_ = nullptr;
    HWND queryDateLabel_ = nullptr;
    HWND statusLabel_ = nullptr;
    HWND addButton_ = nullptr;
    HWND editButton_ = nullptr;
    HWND deleteButton_ = nullptr;
    HWND borrowButton_ = nullptr;
    HWND returnButton_ = nullptr;
    HWND historyButton_ = nullptr;
    HWND statsButton_ = nullptr;
    HWND openButton_ = nullptr;
    HWND saveButton_ = nullptr;
    ProjectData data_;
    std::wstring dataPath_;
    std::wstring asOf_;
    bool dirty_ = false;
    bool destroyed_ = false;
    std::wstring initialPath_;
    bool initialFromArgument_ = false;
    std::vector<EquipmentRow> rows_;
};

bool MainWindow::create(int nCmdShow) {
    WNDCLASSEXW cls = {};
    cls.cbSize = sizeof(cls);
    cls.style = CS_HREDRAW | CS_VREDRAW;
    cls.lpfnWndProc = windowProc;
    cls.cbWndExtra = sizeof(LONG_PTR);
    cls.hInstance = instance_;
    cls.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    cls.lpszMenuName = nullptr;
    cls.lpszClassName = kMainClass;
    if (RegisterClassExW(&cls) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }
    asOf_ = dateOffset(0);
    // 缩放较高或笔记本屏幕较矮时，初始窗口不要遮住底部操作区。
    RECT work = {};
    const bool hasWorkArea = SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0) != FALSE;
    const int width = hasWorkArea ? std::min<int>(px(1240), work.right - work.left) : px(1240);
    const int height = hasWorkArea ? std::min<int>(px(780), work.bottom - work.top) : px(780);
    hwnd_ = CreateWindowExW(0, kMainClass, L"社团器材借还与逾期管理系统",
                            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, hasWorkArea ? work.left + (work.right - work.left - width) / 2 : CW_USEDEFAULT,
                            hasWorkArea ? work.top + (work.bottom - work.top - height) / 2 : CW_USEDEFAULT,
                            width, height, nullptr, nullptr, instance_, this);
    if (hwnd_ == nullptr) {
        return false;
    }
    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);
    if (!initialPath_.empty()) {
        loadPath(std::filesystem::path(initialPath_), initialFromArgument_);
    } else {
        refresh(std::wstring(), false);
        setStatus(L"请点击“打开数据”选择数据文件（也可以打开 data/sample-v1.txt）。");
    }
    return true;
}

void MainWindow::createMenus() {
    HMENU menu = CreateMenu();
    HMENU file = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, ID_FILE_OPEN, L"打开数据文件(&O)...\tCtrl+O");
    AppendMenuW(file, MF_STRING, ID_FILE_SAVE, L"保存数据(&S)\tCtrl+S");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, ID_FILE_EXIT, L"退出(&X)\tAlt+F4");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"文件(&F)");

    HMENU equipment = CreatePopupMenu();
    AppendMenuW(equipment, MF_STRING, ID_ACTION_ADD, L"新增器材(&A)...\tCtrl+N");
    AppendMenuW(equipment, MF_STRING, ID_ACTION_EDIT, L"修改选中器材(&E)...");
    AppendMenuW(equipment, MF_STRING, ID_ACTION_DELETE, L"删除选中器材(&D)...");
    AppendMenuW(equipment, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(equipment, MF_STRING, ID_ACTION_REFRESH, L"刷新当前台账\tF5");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(equipment), L"器材(&E)");

    HMENU loans = CreatePopupMenu();
    AppendMenuW(loans, MF_STRING, ID_ACTION_BORROW, L"借出登记(&B)...\tCtrl+B");
    AppendMenuW(loans, MF_STRING, ID_ACTION_RETURN, L"归还登记(&R)...\tCtrl+R");
    AppendMenuW(loans, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(loans, MF_STRING, ID_ACTION_HISTORY, L"查看借用历史(&H)...\tCtrl+H");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(loans), L"借还(&L)");

    HMENU stats = CreatePopupMenu();
    HMENU sort = CreatePopupMenu();
    AppendMenuW(sort, MF_STRING, ID_SORT_ID_ASC, L"按编号升序");
    AppendMenuW(sort, MF_STRING, ID_SORT_ID_DESC, L"按编号降序");
    AppendMenuW(sort, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(sort, MF_STRING, ID_SORT_NAME_ASC, L"按名称升序");
    AppendMenuW(sort, MF_STRING, ID_SORT_NAME_DESC, L"按名称降序");
    AppendMenuW(sort, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(sort, MF_STRING, ID_SORT_CATEGORY_ASC, L"按类别升序");
    AppendMenuW(sort, MF_STRING, ID_SORT_CATEGORY_DESC, L"按类别降序");
    AppendMenuW(stats, MF_POPUP, reinterpret_cast<UINT_PTR>(sort), L"排序(&O)");
    AppendMenuW(stats, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(stats, MF_STRING, ID_ACTION_STATS, L"分类统计(&T)...");
    AppendMenuW(stats, MF_STRING, ID_SET_QUERY_DATE, L"设置查询日期(&D)...");
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(stats), L"统计(&S)");
    SetMenu(hwnd_, menu);

    ACCEL entries[] = {
        {FCONTROL | FVIRTKEY, 'O', ID_FILE_OPEN},
        {FCONTROL | FVIRTKEY, 'S', ID_FILE_SAVE},
        {FCONTROL | FVIRTKEY, 'N', ID_ACTION_ADD},
        {FCONTROL | FVIRTKEY, 'B', ID_ACTION_BORROW},
        {FCONTROL | FVIRTKEY, 'R', ID_ACTION_RETURN},
        {FCONTROL | FVIRTKEY, 'H', ID_ACTION_HISTORY},
        {FVIRTKEY, VK_F5, ID_ACTION_REFRESH}};
    accelerator_ = CreateAcceleratorTableW(entries, static_cast<int>(sizeof(entries) / sizeof(entries[0])));
}

void MainWindow::createControls() {
    font_ = makeFont(10);
    const wchar_t* staticClass = L"STATIC";
    const DWORD buttonStyle = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
    openButton_ = CreateWindowExW(0, L"BUTTON", L"打开数据", buttonStyle, 0, 0, 0, 0, hwnd_,
                                   reinterpret_cast<HMENU>(ID_FILE_OPEN), instance_, nullptr);
    saveButton_ = CreateWindowExW(0, L"BUTTON", L"保存数据", buttonStyle, 0, 0, 0, 0, hwnd_,
                                   reinterpret_cast<HMENU>(ID_FILE_SAVE), instance_, nullptr);
    searchLabel_ = CreateWindowExW(0, staticClass, L"搜索台账", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwnd_, nullptr,
                                   instance_, nullptr);
    searchEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                  0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(IDC_SEARCH_EDIT), instance_, nullptr);
    filterCombo_ = CreateWindowExW(0, L"COMBOBOX", L"",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                                    0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(IDC_FILTER), instance_, nullptr);
    for (const wchar_t* item : {L"全部状态", L"在库", L"借出中", L"已逾期"}) {
        SendMessageW(filterCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
    }
    SendMessageW(filterCombo_, CB_SETCURSEL, 0, 0);
    searchButton_ = CreateWindowExW(0, L"BUTTON", L"查询", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                    0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(IDC_SEARCH_BUTTON), instance_, nullptr);
    dateButton_ = CreateWindowExW(0, L"BUTTON", L"设置查询日期", buttonStyle, 0, 0, 0, 0, hwnd_,
                                  reinterpret_cast<HMENU>(ID_SET_QUERY_DATE), instance_, nullptr);
    queryDateLabel_ = CreateWindowExW(0, staticClass, L"", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                      0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(IDC_QUERY_DATE), instance_, nullptr);
    list_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                            0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(IDC_LIST), instance_, nullptr);
    ListView_SetExtendedListViewStyle(list_,
                                      LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    const wchar_t* columnNames[] = {L"编号", L"名称", L"类别", L"状态", L"应还日期"};
    const int columnWidths[] = {150, 320, 180, 150, 190};
    for (int i = 0; i < 5; ++i) {
        LVCOLUMNW column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        column.fmt = LVCFMT_LEFT;
        column.cx = px(columnWidths[i]);
        column.pszText = const_cast<LPWSTR>(columnNames[i]);
        ListView_InsertColumn(list_, i, &column);
    }
    auto makeAction = [this, &buttonStyle](const wchar_t* text, int id) -> HWND {
        return CreateWindowExW(0, L"BUTTON", text, buttonStyle, 0, 0, 0, 0, hwnd_,
                               reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance_, nullptr);
    };
    addButton_ = makeAction(L"新增器材", ID_ACTION_ADD);
    editButton_ = makeAction(L"编辑器材", ID_ACTION_EDIT);
    deleteButton_ = makeAction(L"删除器材", ID_ACTION_DELETE);
    borrowButton_ = makeAction(L"借出登记", ID_ACTION_BORROW);
    returnButton_ = makeAction(L"归还登记", ID_ACTION_RETURN);
    historyButton_ = makeAction(L"借用历史", ID_ACTION_HISTORY);
    statsButton_ = makeAction(L"分类统计", ID_ACTION_STATS);
    statusLabel_ = CreateWindowExW(0, staticClass, L"就绪", WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP | SS_CENTERIMAGE,
                                    0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(IDC_STATUS), instance_, nullptr);

    for (HWND control : {openButton_, saveButton_, searchLabel_, searchEdit_, filterCombo_, searchButton_, dateButton_,
                         queryDateLabel_, list_, addButton_, editButton_, deleteButton_, borrowButton_, returnButton_,
                         historyButton_, statsButton_, statusLabel_}) {
        setControlFont(control, font_);
    }
    RECT client = {};
    GetClientRect(hwnd_, &client);
    layoutControls(client.right - client.left, client.bottom - client.top);
    updateDateLabel();
    updateTitle();
    SendMessageW(list_, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    updateActions();
    SetFocus(searchEdit_);
}

void MainWindow::layoutControls(int width, int height) {
    if (list_ == nullptr) {
        return;
    }
    const int margin = px(16);
    const int top = px(14);
    int x = margin;
    // 顶部搜索与文件工具条。
    MoveWindow(searchLabel_, x, top + px(4), px(68), px(24), TRUE);
    x += px(72);
    MoveWindow(searchEdit_, x, top, px(242), px(30), TRUE);
    x += px(250);
    MoveWindow(filterCombo_, x, top, px(132), px(200), TRUE);
    x += px(140);
    MoveWindow(searchButton_, x, top, px(72), px(30), TRUE);
    x += px(80);
    MoveWindow(dateButton_, x, top, px(130), px(30), TRUE);
    x += px(138);
    MoveWindow(queryDateLabel_, x, top + px(3), px(206), px(24), TRUE);
    const int right = width - margin;
    const int saveWidth = px(104);
    const int openWidth = px(96);
    // 日期右侧留出间距，空间不足时把文件操作移到下一行。
    const int openX = right - saveWidth - px(8) - openWidth;
    const int fileTop = openX < x + px(206) + px(8) ? top + px(38) : top;
    MoveWindow(saveButton_, right - saveWidth, fileTop, saveWidth, px(30), TRUE);
    MoveWindow(openButton_, openX, fileTop, openWidth, px(30), TRUE);

    const int listTop = fileTop + px(44);
    const int statusHeight = px(28);
    const int statusTop = height - px(10) - statusHeight;
    const int actionHeight = px(34);
    const int actionTop = statusTop - px(10) - actionHeight;
    MoveWindow(list_, margin, listTop, width - 2 * margin, actionTop - listTop, TRUE);
    RECT listClient = {};
    GetClientRect(list_, &listClient);
    // 只让末列填充余宽，窗口缩小时也要收回之前增加的宽度。
    int remaining = listClient.right;
    for (int i = 0; i < 4; ++i) {
        remaining -= ListView_GetColumnWidth(list_, i);
    }
    ListView_SetColumnWidth(list_, 4, std::max(px(106), remaining));
    MoveWindow(statusLabel_, margin, statusTop, width - 2 * margin, statusHeight, TRUE);

    const int gap = px(10);
    const int buttonWidth = std::min(px(134), (width - 2 * margin - 6 * gap) / 7);
    int actionX = margin;
    for (HWND button : {addButton_, editButton_, deleteButton_, borrowButton_, returnButton_, historyButton_, statsButton_}) {
        MoveWindow(button, actionX, actionTop, buttonWidth, actionHeight, TRUE);
        actionX += buttonWidth + gap;
    }
}

void MainWindow::updateTitle() {
    std::wstring title = L"社团器材借还与逾期管理系统";
    if (!dataPath_.empty()) {
        title += L" - " + std::filesystem::path(dataPath_).filename().wstring();
    } else {
        title += L" - 未加载数据";
    }
    if (dirty_) {
        title += L" *";
    }
    SetWindowTextW(hwnd_, title.c_str());
}

void MainWindow::updateDateLabel() {
    SetWindowTextW(queryDateLabel_, (L"查询日期：" + asOf_).c_str());
}

void MainWindow::setStatus(const std::wstring& text) {
    SetWindowTextW(statusLabel_, text.c_str());
}

const EquipmentRow* MainWindow::selectedRow() const {
    if (list_ == nullptr) {
        return nullptr;
    }
    const int index = ListView_GetNextItem(list_, -1, LVNI_SELECTED);
    if (index < 0 || static_cast<std::size_t>(index) >= rows_.size()) {
        return nullptr;
    }
    return &rows_[static_cast<std::size_t>(index)];
}

void MainWindow::updateActions() {
    const EquipmentRow* row = selectedRow();
    const bool loaded = !dataPath_.empty();
    const bool hasSelection = row != nullptr;
    EnableWindow(addButton_, loaded ? TRUE : FALSE);
    EnableWindow(editButton_, hasSelection ? TRUE : FALSE);
    EnableWindow(deleteButton_, hasSelection ? TRUE : FALSE);
    EnableWindow(borrowButton_, hasSelection && row->status == Status::Available ? TRUE : FALSE);
    EnableWindow(returnButton_, hasSelection && row->status != Status::Available ? TRUE : FALSE);
    EnableWindow(historyButton_, hasSelection ? TRUE : FALSE);
    EnableWindow(statsButton_, loaded ? TRUE : FALSE);
    EnableWindow(saveButton_, loaded ? TRUE : FALSE);
    EnableWindow(dateButton_, loaded ? TRUE : FALSE);
    EnableWindow(searchButton_, loaded ? TRUE : FALSE);
    EnableWindow(searchEdit_, loaded ? TRUE : FALSE);
    EnableWindow(filterCombo_, loaded ? TRUE : FALSE);
}

bool MainWindow::ensureLoaded() {
    if (!dataPath_.empty()) {
        return true;
    }
    MessageBoxW(hwnd_, L"请先打开数据文件。\n可以点击右上角“打开数据”，或使用菜单“文件 → 打开数据文件”。",
                L"尚未加载数据", MB_OK | MB_ICONINFORMATION);
    return false;
}

void MainWindow::refresh(const std::wstring& keepId, bool reportEmpty) {
    std::wstring selected = keepId;
    if (selected.empty()) {
        const EquipmentRow* previous = selectedRow();
        if (previous != nullptr) {
            selected = widen(previous->item.id);
        }
    }
    rows_.clear();
    ListView_DeleteAllItems(list_);
    if (!dataPath_.empty()) {
        std::wstring keyword = trim(getText(searchEdit_));
        StatusFilter filter = StatusFilter::All;
        const int selectedFilter = static_cast<int>(SendMessageW(filterCombo_, CB_GETCURSEL, 0, 0));
        if (selectedFilter == 1) {
            filter = StatusFilter::Available;
        } else if (selectedFilter == 2) {
            filter = StatusFilter::Borrowed;
        } else if (selectedFilter == 3) {
            filter = StatusFilter::Overdue;
        }
        const Result result = equipment::queryEquipment(data_, narrow(keyword), filter, narrow(asOf_), rows_);
        if (result.error != Error::None) {
            setStatus(L"查询失败：" + errorMessage(result.error, result.line));
            updateActions();
            return;
        }
    }
    for (std::size_t i = 0; i < rows_.size(); ++i) {
        const EquipmentRow& row = rows_[i];
        const std::wstring id = widen(row.item.id);
        const std::wstring name = widen(row.item.name);
        const std::wstring category = widen(row.item.category);
        const std::wstring status = statusText(row.status);
        const std::wstring due = row.dueOn.empty() ? L"-" : widen(row.dueOn);
        LVITEMW item = {};
        item.mask = LVIF_TEXT;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<LPWSTR>(id.c_str());
        ListView_InsertItem(list_, &item);
        ListView_SetItemText(list_, static_cast<int>(i), 1, const_cast<LPWSTR>(name.c_str()));
        ListView_SetItemText(list_, static_cast<int>(i), 2, const_cast<LPWSTR>(category.c_str()));
        ListView_SetItemText(list_, static_cast<int>(i), 3, const_cast<LPWSTR>(status.c_str()));
        ListView_SetItemText(list_, static_cast<int>(i), 4, const_cast<LPWSTR>(due.c_str()));
        if (id == selected) {
            ListView_SetItemState(list_, static_cast<int>(i), LVIS_SELECTED | LVIS_FOCUSED,
                                  LVIS_SELECTED | LVIS_FOCUSED);
        }
    }
    updateActions();
    if (dataPath_.empty()) {
        return;
    }
    if (rows_.empty()) {
        if (reportEmpty) {
            setStatus(L"未找到匹配器材（查询日期 " + asOf_ + L"）");
        }
    } else {
        std::wstring message = L"共 " + std::to_wstring(rows_.size()) + L" 件（查询日期 " + asOf_ + L"）";
        if (dirty_) {
            message += L" · 有未保存的修改";
        }
        setStatus(message);
    }
}

bool MainWindow::loadPath(const std::filesystem::path& path, bool announceError) {
    const Result result = equipment::loadData(path, data_);
    if (result.error != Error::None) {
        const std::wstring message = L"加载失败：" + errorMessage(result.error, result.line)
                                     + L"\n当前数据和保存路径保持不变。";
        if (announceError) {
            MessageBoxW(hwnd_, message.c_str(), L"加载失败", MB_OK | MB_ICONERROR);
        } else {
            setStatus(message);
        }
        return false;
    }
    dataPath_ = path.wstring();
    dirty_ = false;
    SetWindowTextW(searchEdit_, L"");
    SendMessageW(filterCombo_, CB_SETCURSEL, 0, 0);
    updateTitle();
    refresh();
    setStatus(L"加载成功：器材 " + std::to_wstring(countEquipmentData(data_)) + L" 件，借用记录 "
              + std::to_wstring(countLoansData(data_)) + L" 条（查询日期 " + asOf_ + L"）");
    return true;
}

bool MainWindow::saveCurrent() {
    if (dataPath_.empty()) {
        MessageBoxW(hwnd_, L"尚未加载数据文件，无法保存。", L"保存数据", MB_OK | MB_ICONINFORMATION);
        return false;
    }
    const Result result = equipment::saveData(std::filesystem::path(dataPath_), data_);
    if (result.error != Error::None) {
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"保存失败", MB_OK | MB_ICONERROR);
        setStatus(L"保存失败：" + errorMessage(result.error, result.line));
        return false;
    }
    dirty_ = false;
    updateTitle();
    refresh(std::wstring(), false);
    setStatus(L"保存成功：" + dataPath_);
    return true;
}

void MainWindow::openFileDialog() {
    if (dirty_) {
        const int choice = MessageBoxW(hwnd_, L"当前有未保存的修改，继续打开其他文件会丢失这些修改。\n\n是否继续？",
                                       L"未保存的修改", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (choice != IDYES) {
            return;
        }
    }
    wchar_t file[4096] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = hwnd_;
    dialog.lpstrFilter = L"数据文件 (*.txt)\0*.txt\0所有文件 (*.*)\0*.*\0";
    dialog.lpstrFile = file;
    dialog.nMaxFile = static_cast<DWORD>(sizeof(file) / sizeof(file[0]));
    dialog.lpstrTitle = L"打开数据文件";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    dialog.lpstrDefExt = L"txt";
    if (GetOpenFileNameW(&dialog) == FALSE) {
        return;
    }
    loadPath(std::filesystem::path(file), true);
}

void MainWindow::attemptClose() {
    if (dirty_) {
        const int choice = MessageBoxW(hwnd_, L"当前有未保存的修改，是否放弃修改并退出？",
                                       L"确认退出", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (choice != IDYES) {
            return;
        }
    }
    DestroyWindow(hwnd_);
}

void MainWindow::promptAdd() {
    if (!ensureLoaded()) {
        return;
    }
    FormSpec form;
    form.title = L"新增器材";
    form.labels = {L"器材编号", L"器材名称", L"类别"};
    form.values = {L"", L"", L""};
    form.readOnly = {false, false, false};
    for (;;) {
        if (!showFormDialog(hwnd_, form)) {
            return;
        }
        for (std::wstring& value : form.values) {
            value = trim(value);
        }
        Equipment item;
        item.id = narrow(form.values[0]);
        item.name = narrow(form.values[1]);
        item.category = narrow(form.values[2]);
        const Result result = equipment::addEquipment(data_, item);
        if (result.error == Error::None) {
            dirty_ = true;
            updateTitle();
            refresh(widen(item.id));
            setStatus(L"新增成功：" + widen(item.id) + L" " + widen(item.name));
            return;
        }
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"新增失败", MB_OK | MB_ICONERROR);
    }
}

void MainWindow::promptEdit() {
    if (!ensureLoaded()) {
        return;
    }
    const EquipmentRow* row = selectedRow();
    if (row == nullptr) {
        MessageBoxW(hwnd_, L"请先在台账中选中一件器材。", L"编辑器材", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const Equipment original = row->item;
    FormSpec form;
    form.title = L"编辑器材";
    form.labels = {L"器材编号（不可修改）", L"新名称", L"新类别"};
    form.values = {widen(original.id), widen(original.name), widen(original.category)};
    form.readOnly = {true, false, false};
    for (;;) {
        if (!showFormDialog(hwnd_, form)) {
            return;
        }
        form.values[1] = trim(form.values[1]);
        form.values[2] = trim(form.values[2]);
        const Result result = equipment::updateEquipment(data_, original.id, narrow(form.values[1]),
                                                         narrow(form.values[2]));
        if (result.error == Error::None) {
            dirty_ = true;
            updateTitle();
            refresh(widen(original.id));
            setStatus(L"修改成功：" + widen(original.id));
            return;
        }
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"修改失败", MB_OK | MB_ICONERROR);
    }
}

void MainWindow::promptDelete() {
    if (!ensureLoaded()) {
        return;
    }
    const EquipmentRow* row = selectedRow();
    if (row == nullptr) {
        MessageBoxW(hwnd_, L"请先在台账中选中一件器材。", L"删除器材", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const Equipment original = row->item;
    const std::wstring prompt = L"确定删除器材 " + widen(original.id) + L"（" + widen(original.name) + L"）吗？";
    if (MessageBoxW(hwnd_, prompt.c_str(), L"确认删除", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    const Result result = equipment::removeEquipment(data_, original.id);
    if (result.error != Error::None) {
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"删除失败", MB_OK | MB_ICONERROR);
        setStatus(L"删除失败：" + errorMessage(result.error, result.line));
        return;
    }
    dirty_ = true;
    updateTitle();
    refresh();
    setStatus(L"删除成功：" + widen(original.id));
}

void MainWindow::promptBorrow() {
    if (!ensureLoaded()) {
        return;
    }
    const EquipmentRow* row = selectedRow();
    if (row == nullptr) {
        MessageBoxW(hwnd_, L"请先在台账中选中要借出的器材。", L"借出登记", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (row->status != Status::Available) {
        MessageBoxW(hwnd_, (L"器材 " + widen(row->item.id) + L" 当前为“" + statusText(row->status)
                            + L"”，不能重复借出。").c_str(), L"借出登记", MB_OK | MB_ICONWARNING);
        return;
    }
    const Equipment original = row->item;
    FormSpec form;
    form.title = L"借出登记";
    form.labels = {L"器材编号（不可修改）", L"借用人代号（如 U01）", L"借出日期（YYYY-MM-DD）", L"应还日期（YYYY-MM-DD）"};
    form.values = {widen(original.id), L"", dateOffset(0), dateOffset(7)};
    form.readOnly = {true, false, false, false};
    for (;;) {
        if (!showFormDialog(hwnd_, form)) {
            return;
        }
        form.values[1] = trim(form.values[1]);
        form.values[2] = trim(form.values[2]);
        form.values[3] = trim(form.values[3]);
        const Result result = equipment::borrowEquipment(data_, original.id, narrow(form.values[1]),
                                                         narrow(form.values[2]), narrow(form.values[3]));
        if (result.error == Error::None) {
            dirty_ = true;
            updateTitle();
            refresh(widen(original.id));
            setStatus(L"借出成功：" + widen(original.id) + L" → " + form.values[1] + L"，应还 " + form.values[3]);
            return;
        }
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"借出失败", MB_OK | MB_ICONERROR);
    }
}

void MainWindow::promptReturn() {
    if (!ensureLoaded()) {
        return;
    }
    const EquipmentRow* row = selectedRow();
    if (row == nullptr) {
        MessageBoxW(hwnd_, L"请先在台账中选中要归还的器材。", L"归还登记", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (row->status == Status::Available) {
        MessageBoxW(hwnd_, (L"器材 " + widen(row->item.id) + L" 当前没有未归还记录，不能重复归还。").c_str(),
                    L"归还登记", MB_OK | MB_ICONWARNING);
        return;
    }
    const Equipment original = row->item;
    FormSpec form;
    form.title = L"归还登记";
    form.labels = {L"器材编号（不可修改）", L"归还日期（YYYY-MM-DD）"};
    form.values = {widen(original.id), dateOffset(0)};
    form.readOnly = {true, false};
    for (;;) {
        if (!showFormDialog(hwnd_, form)) {
            return;
        }
        form.values[1] = trim(form.values[1]);
        const Result result = equipment::returnEquipment(data_, original.id, narrow(form.values[1]));
        if (result.error == Error::None) {
            dirty_ = true;
            updateTitle();
            refresh(widen(original.id));
            setStatus(L"归还成功：" + widen(original.id) + L"，归还日期 " + form.values[1]);
            return;
        }
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"归还失败", MB_OK | MB_ICONERROR);
    }
}

void MainWindow::showHistory() {
    if (!ensureLoaded()) {
        return;
    }
    const EquipmentRow* row = selectedRow();
    if (row == nullptr) {
        MessageBoxW(hwnd_, L"请先在台账中选中一件器材。", L"借用历史", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const std::string id = row->item.id;
    std::vector<Loan> history;
    const Result result = equipment::getLoanHistory(data_, id, history);
    if (result.error != Error::None) {
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"借用历史", MB_OK | MB_ICONERROR);
        return;
    }
    if (history.empty()) {
        MessageBoxW(hwnd_, (L"器材 " + widen(id) + L" 暂无借用记录。").c_str(), L"借用历史",
                    MB_OK | MB_ICONINFORMATION);
        return;
    }
    ListSpec spec;
    spec.title = L"借用历史 - " + widen(id) + L" " + widen(row->item.name);
    spec.columns = {L"借用人", L"借出日期", L"应还日期", L"归还日期"};
    spec.widths = {130, 170, 170, 170};
    for (const Loan& loan : history) {
        spec.rows.push_back({widen(loan.borrowerCode), widen(loan.borrowedOn), widen(loan.dueOn),
                             loan.returnedOn.empty() ? L"未归还" : widen(loan.returnedOn)});
    }
    showListDialog(hwnd_, spec);
    setStatus(L"器材 " + widen(id) + L" 共 " + std::to_wstring(history.size()) + L" 条借用记录");
}

void MainWindow::showStatistics() {
    if (!ensureLoaded()) {
        return;
    }
    std::vector<CategoryCount> counts;
    const Result result = equipment::countByCategory(data_, narrow(asOf_), counts);
    if (result.error != Error::None) {
        MessageBoxW(hwnd_, errorMessage(result.error, result.line).c_str(), L"分类统计", MB_OK | MB_ICONERROR);
        return;
    }
    ListSpec spec;
    spec.title = L"分类统计（查询日期 " + asOf_ + L"）";
    spec.columns = {L"类别", L"在库", L"借出中", L"已逾期", L"合计"};
    spec.widths = {180, 110, 110, 110, 110};
    unsigned int totalAvailable = 0;
    unsigned int totalBorrowed = 0;
    unsigned int totalOverdue = 0;
    for (const CategoryCount& count : counts) {
        totalAvailable += count.available;
        totalBorrowed += count.borrowed;
        totalOverdue += count.overdue;
        spec.rows.push_back({widen(count.category), std::to_wstring(count.available), std::to_wstring(count.borrowed),
                             std::to_wstring(count.overdue), std::to_wstring(count.available + count.borrowed + count.overdue)});
    }
    spec.rows.push_back({L"合计", std::to_wstring(totalAvailable), std::to_wstring(totalBorrowed),
                         std::to_wstring(totalOverdue), std::to_wstring(totalAvailable + totalBorrowed + totalOverdue)});
    showListDialog(hwnd_, spec);
    setStatus(L"分类统计完成：查询日期 " + asOf_ + L"，共 " + std::to_wstring(counts.size()) + L" 个类别");
}

void MainWindow::promptQueryDate() {
    if (!ensureLoaded()) {
        return;
    }
    FormSpec form;
    form.title = L"设置查询日期";
    form.labels = {L"查询日期（YYYY-MM-DD）"};
    form.values = {asOf_};
    form.readOnly = {false};
    for (;;) {
        if (!showFormDialog(hwnd_, form)) {
            return;
        }
        form.values[0] = trim(form.values[0]);
        const std::string candidate = narrow(form.values[0]);
        if (equipment::isValidDate(candidate)) {
            asOf_ = form.values[0];
            updateDateLabel();
            refresh();
            setStatus(L"查询日期已设置为 " + asOf_);
            return;
        }
        MessageBoxW(hwnd_, L"日期不合法，应为有效的 YYYY-MM-DD（例如 2026-12-06）。", L"日期不合法",
                    MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::sortBy(SortKey key, SortOrder order, const wchar_t* label) {
    if (!ensureLoaded()) {
        return;
    }
    const std::wstring selected = selectedRow() != nullptr ? widen(selectedRow()->item.id) : std::wstring();
    equipment::sortEquipment(data_, key, order);
    dirty_ = true;
    updateTitle();
    refresh(selected);
    setStatus(std::wstring(L"排序完成：") + label);
}

bool MainWindow::handleMessage(UINT message, WPARAM wParam, LPARAM lParam, LRESULT& result) {
    switch (message) {
        case WM_CREATE:
            createMenus();
            createControls();
            result = 0;
            return true;
        case WM_SIZE:
            layoutControls(LOWORD(lParam), HIWORD(lParam));
            result = 0;
            return true;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* info = reinterpret_cast<MINMAXINFO*>(lParam);
            info->ptMinTrackSize.x = px(980);
            info->ptMinTrackSize.y = px(560);
            result = 0;
            return true;
        }
        case WM_CTLCOLORSTATIC: {
            const HWND control = reinterpret_cast<HWND>(lParam);
            if (GetDlgCtrlID(control) == IDC_QUERY_DATE || GetDlgCtrlID(control) == IDC_STATUS) {
                HDC dc = reinterpret_cast<HDC>(wParam);
                static HBRUSH softBrush = CreateSolidBrush(RGB(239, 245, 252));
                SetBkColor(dc, RGB(239, 245, 252));
                result = reinterpret_cast<LRESULT>(softBrush);
                return true;
            }
            break;
        }
        case WM_NOTIFY: {
            const NMHDR* header = reinterpret_cast<const NMHDR*>(lParam);
            if (header->idFrom == IDC_LIST && header->code == NM_CUSTOMDRAW) {
                NMLVCUSTOMDRAW* draw = reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
                if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) {
                    result = CDRF_NOTIFYITEMDRAW;
                    return true;
                }
                if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                    result = CDRF_NOTIFYSUBITEMDRAW;
                    return true;
                }
                if (draw->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) {
                    const std::size_t row = static_cast<std::size_t>(draw->nmcd.dwItemSpec);
                    if (draw->iSubItem == 3 && row < rows_.size()) {
                        COLORREF color = RGB(31, 41, 55);
                        switch (rows_[row].status) {
                            case Status::Available:
                                color = RGB(21, 128, 61);
                                break;
                            case Status::Borrowed:
                                color = RGB(29, 78, 216);
                                break;
                            case Status::Overdue:
                                color = RGB(185, 28, 28);
                                break;
                        }
                        draw->clrText = color;
                        SetTextColor(draw->nmcd.hdc, color);
                        result = CDRF_NEWFONT;
                        return true;
                    }
                    result = CDRF_DODEFAULT;
                    return true;
                }
                result = CDRF_DODEFAULT;
                return true;
            }
            if (header->idFrom == IDC_LIST && header->code == LVN_ITEMCHANGED) {
                updateActions();
            }
            break;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wParam);
            const WORD notification = HIWORD(wParam);
            const HWND control = reinterpret_cast<HWND>(lParam);
            if (control == filterCombo_ && notification == CBN_SELCHANGE) {
                refresh();
                result = 0;
                return true;
            }
            if (id == IDC_SEARCH_BUTTON && notification == BN_CLICKED) {
                refresh();
                result = 0;
                return true;
            }
            if (id == ID_FILE_OPEN) {
                openFileDialog();
            } else if (id == ID_FILE_SAVE) {
                saveCurrent();
            } else if (id == ID_FILE_EXIT) {
                PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            } else if (id == ID_ACTION_ADD) {
                promptAdd();
            } else if (id == ID_ACTION_EDIT) {
                promptEdit();
            } else if (id == ID_ACTION_DELETE) {
                promptDelete();
            } else if (id == ID_ACTION_REFRESH) {
                refresh();
                setStatus(L"台账已刷新（查询日期 " + asOf_ + L"）");
            } else if (id == ID_ACTION_BORROW) {
                promptBorrow();
            } else if (id == ID_ACTION_RETURN) {
                promptReturn();
            } else if (id == ID_ACTION_HISTORY) {
                showHistory();
            } else if (id == ID_ACTION_STATS) {
                showStatistics();
            } else if (id == ID_SET_QUERY_DATE) {
                promptQueryDate();
            } else if (id == ID_SORT_ID_ASC) {
                sortBy(SortKey::Id, SortOrder::Ascending, L"编号升序");
            } else if (id == ID_SORT_ID_DESC) {
                sortBy(SortKey::Id, SortOrder::Descending, L"编号降序");
            } else if (id == ID_SORT_NAME_ASC) {
                sortBy(SortKey::Name, SortOrder::Ascending, L"名称升序");
            } else if (id == ID_SORT_NAME_DESC) {
                sortBy(SortKey::Name, SortOrder::Descending, L"名称降序");
            } else if (id == ID_SORT_CATEGORY_ASC) {
                sortBy(SortKey::Category, SortOrder::Ascending, L"类别升序");
            } else if (id == ID_SORT_CATEGORY_DESC) {
                sortBy(SortKey::Category, SortOrder::Descending, L"类别降序");
            } else {
                return false;
            }
            result = 0;
            return true;
        }
        case WM_CLOSE:
            attemptClose();
            result = 0;
            return true;
        case WM_DESTROY:
            if (!destroyed_) {
                destroyed_ = true;
                equipment::clear(data_);
                if (font_ != nullptr) {
                    DeleteObject(font_);
                    font_ = nullptr;
                }
                if (accelerator_ != nullptr) {
                    DestroyAcceleratorTable(accelerator_);
                    accelerator_ = nullptr;
                }
                PostQuitMessage(0);
            }
            result = 0;
            return true;
        default:
            break;
    }
    return false;
}

LRESULT CALLBACK MainWindow::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = nullptr;
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self != nullptr) {
        LRESULT result = 0;
        if (self->handleMessage(message, wParam, lParam, result)) {
            return result;
        }
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int nCmdShow) {
    (void)SetProcessDPIAware();
    INITCOMMONCONTROLSEX common = {};
    common.dwSize = sizeof(common);
    common.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES | ICC_BAR_CLASSES;
    InitCommonControlsEx(&common);

    HDC screen = GetDC(nullptr);
    if (screen != nullptr) {
        g_dpi = GetDeviceCaps(screen, LOGPIXELSX);
        ReleaseDC(nullptr, screen);
    }
    if (g_dpi <= 0) {
        g_dpi = 96;
    }

    std::wstring initialPath;
    bool fromArgument = false;
    int argc = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (args != nullptr) {
        if (argc > 1) {
            initialPath = args[1];
            fromArgument = true;
        }
        LocalFree(args);
    }
    if (initialPath.empty()) {
        wchar_t moduleFile[4096] = {};
        if (GetModuleFileNameW(nullptr, moduleFile, static_cast<DWORD>(sizeof(moduleFile) / sizeof(moduleFile[0]))) > 0) {
            const std::filesystem::path exeDir = std::filesystem::path(moduleFile).parent_path();
            const std::filesystem::path candidates[] = {
                exeDir / L"data" / L"sample-v1.txt",
                exeDir.parent_path() / L"data" / L"sample-v1.txt",
                std::filesystem::path(L"data") / L"sample-v1.txt"};
            for (const std::filesystem::path& candidate : candidates) {
                std::error_code ec;
                if (std::filesystem::exists(candidate, ec) && !ec) {
                    initialPath = candidate.wstring();
                    break;
                }
            }
        }
    }

    MainWindow window(instance, initialPath, fromArgument);
    if (!window.create(nCmdShow)) {
        MessageBoxW(nullptr, L"无法创建主窗口。", L"社团器材借还与逾期管理系统", MB_OK | MB_ICONERROR);
        return 1;
    }
    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (window.accelerator() == nullptr || TranslateAcceleratorW(window.hwnd(), window.accelerator(), &msg) == 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}
