#include "win32_window.h"

#include <dwmapi.h>

#include <algorithm>
#include <flutter_windows.h>

#include "resource.h"

namespace {

// Window attributes, redefined for Windows SDKs older than 10.0.22000.0.
// https://learn.microsoft.com/windows/win32/api/dwmapi/ne-dwmapi-dwmwindowattribute
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif

// Ice palette (lib/ui.dart WatchyColors): bg, text, stroke.
constexpr COLORREF kDarkCaption = RGB(0x0A, 0x0F, 0x16);
constexpr COLORREF kDarkText = RGB(0xEE, 0xF4, 0xFA);
constexpr COLORREF kDarkBorder = RGB(0x2B, 0x37, 0x48);
constexpr COLORREF kLightCaption = RGB(0xF4, 0xF7, 0xFA);
constexpr COLORREF kLightText = RGB(0x0A, 0x0F, 0x16);
constexpr COLORREF kLightBorder = RGB(0xD3, 0xDB, 0xE5);

// A value of 0 means apps should use dark mode.
constexpr const wchar_t kThemeKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
constexpr const wchar_t kThemeValue[] = L"AppsUseLightTheme";

// Where the last window position is kept.
constexpr const wchar_t kSettingsKey[] = L"Software\\Watchy";
constexpr const wchar_t kPlacementValue[] = L"WindowPlacement";

// The number of Win32Window objects that currently exist.
static int g_active_window_count = 0;

int Scale(int source, double scale_factor) {
  return static_cast<int>(source * scale_factor);
}

bool SystemPrefersDark() {
  DWORD light_mode;
  DWORD size = sizeof(light_mode);
  LSTATUS result = RegGetValue(HKEY_CURRENT_USER, kThemeKey, kThemeValue,
                               RRF_RT_REG_DWORD, nullptr, &light_mode, &size);
  return result == ERROR_SUCCESS ? light_mode == 0 : true;  // Ice is dark first
}

bool LoadPlacement(WINDOWPLACEMENT* placement) {
  DWORD size = sizeof(*placement);
  LSTATUS result = RegGetValue(HKEY_CURRENT_USER, kSettingsKey, kPlacementValue,
                               RRF_RT_REG_BINARY, nullptr, placement, &size);
  return result == ERROR_SUCCESS && size == sizeof(*placement) &&
         placement->length == sizeof(*placement);
}

}  // namespace

// Manages the Win32Window's window class registration.
class WindowClassRegistrar {
 public:
  ~WindowClassRegistrar() = default;

  static WindowClassRegistrar* GetInstance() {
    if (!instance_) {
      instance_ = new WindowClassRegistrar();
    }
    return instance_;
  }

  const wchar_t* GetWindowClass();

  void UnregisterWindowClass();

 private:
  WindowClassRegistrar() = default;

  static WindowClassRegistrar* instance_;

  bool class_registered_ = false;
};

WindowClassRegistrar* WindowClassRegistrar::instance_ = nullptr;

const wchar_t* WindowClassRegistrar::GetWindowClass() {
  if (!class_registered_) {
    WNDCLASS window_class{};
    window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    window_class.lpszClassName = Win32Window::kClassName;
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.hInstance = GetModuleHandle(nullptr);
    window_class.hIcon =
        LoadIcon(window_class.hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    window_class.hbrBackground = 0;  // WM_ERASEBKGND paints the Ice background
    window_class.lpfnWndProc = Win32Window::WndProc;
    RegisterClass(&window_class);
    class_registered_ = true;
  }
  return Win32Window::kClassName;
}

void WindowClassRegistrar::UnregisterWindowClass() {
  UnregisterClass(Win32Window::kClassName, nullptr);
  class_registered_ = false;
}

Win32Window::Win32Window() {
  ++g_active_window_count;
}

Win32Window::~Win32Window() {
  --g_active_window_count;
  Destroy();
  if (background_) {
    DeleteObject(background_);
  }
}

bool Win32Window::Create(const std::wstring& title,
                         const Size& size,
                         const Size& min_size) {
  Destroy();
  min_size_ = min_size;

  const wchar_t* window_class =
      WindowClassRegistrar::GetInstance()->GetWindowClass();

  // Centre on the primary monitor's work area, at that monitor's scale.
  HMONITOR monitor = MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
  MONITORINFO info{sizeof(MONITORINFO)};
  GetMonitorInfo(monitor, &info);
  const RECT& work = info.rcWork;
  double scale = FlutterDesktopGetDpiForMonitor(monitor) / 96.0;
  int width = Scale(size.width, scale);
  int height = Scale(size.height, scale);
  width = (std::min)(width, static_cast<int>(work.right - work.left));
  height = (std::min)(height, static_cast<int>(work.bottom - work.top));
  int x = work.left + (work.right - work.left - width) / 2;
  int y = work.top + (work.bottom - work.top - height) / 2;

  HWND window = CreateWindowEx(
      0, window_class, title.c_str(), WS_OVERLAPPEDWINDOW, x, y, width, height,
      nullptr, nullptr, GetModuleHandle(nullptr), this);
  if (!window) {
    return false;
  }

  // The last position and size. Windows moves it back on screen if the
  // monitor it was on is gone.
  WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT)};
  if (LoadPlacement(&placement)) {
    show_command_ = placement.showCmd == SW_SHOWMAXIMIZED ? SW_SHOWMAXIMIZED
                                                          : SW_SHOWNORMAL;
    placement.showCmd = SW_HIDE;
    SetWindowPlacement(window, &placement);
  }

  ApplySystemChrome();

  return OnCreate();
}

bool Win32Window::Show() {
  return ShowWindow(window_handle_, show_command_);
}

void Win32Window::SetChrome(bool dark, COLORREF caption, COLORREF text,
                            COLORREF border) {
  app_chrome_ = true;
  dark_ = dark;
  caption_ = caption;
  text_ = text;
  border_ = border;
  ApplyChrome();
}

void Win32Window::ApplySystemChrome() {
  if (app_chrome_) {
    return;
  }
  dark_ = SystemPrefersDark();
  caption_ = dark_ ? kDarkCaption : kLightCaption;
  text_ = dark_ ? kDarkText : kLightText;
  border_ = dark_ ? kDarkBorder : kLightBorder;
  ApplyChrome();
}

void Win32Window::ApplyChrome() {
  if (!window_handle_) {
    return;
  }
  BOOL dark = dark_;
  DwmSetWindowAttribute(window_handle_, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark,
                        sizeof(dark));
  // Windows 11 (build 22000+); older builds ignore these.
  DwmSetWindowAttribute(window_handle_, DWMWA_CAPTION_COLOR, &caption_,
                        sizeof(caption_));
  DwmSetWindowAttribute(window_handle_, DWMWA_TEXT_COLOR, &text_,
                        sizeof(text_));
  DwmSetWindowAttribute(window_handle_, DWMWA_BORDER_COLOR, &border_,
                        sizeof(border_));
  if (background_) {
    DeleteObject(background_);
  }
  background_ = CreateSolidBrush(caption_);
  InvalidateRect(window_handle_, nullptr, TRUE);
}

void Win32Window::SetFullscreen(bool fullscreen) {
  if (fullscreen == fullscreen_ || !window_handle_) {
    return;
  }
  if (fullscreen) {
    saved_style_ = GetWindowLongPtr(window_handle_, GWL_STYLE);
    saved_placement_.length = sizeof(WINDOWPLACEMENT);
    GetWindowPlacement(window_handle_, &saved_placement_);
    MONITORINFO info{sizeof(MONITORINFO)};
    GetMonitorInfo(MonitorFromWindow(window_handle_, MONITOR_DEFAULTTONEAREST),
                   &info);
    SetWindowLongPtr(window_handle_, GWL_STYLE,
                     saved_style_ & ~WS_OVERLAPPEDWINDOW);
    const RECT& r = info.rcMonitor;
    SetWindowPos(window_handle_, HWND_TOP, r.left, r.top, r.right - r.left,
                 r.bottom - r.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  } else {
    SetWindowLongPtr(window_handle_, GWL_STYLE, saved_style_);
    SetWindowPlacement(window_handle_, &saved_placement_);
    SetWindowPos(window_handle_, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER |
                     SWP_FRAMECHANGED);
  }
  fullscreen_ = fullscreen;
}

void Win32Window::SavePlacement() {
  WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT)};
  if (fullscreen_) {
    placement = saved_placement_;
  } else if (!GetWindowPlacement(window_handle_, &placement)) {
    return;
  }
  if (placement.showCmd == SW_SHOWMINIMIZED) {
    placement.showCmd = (placement.flags & WPF_RESTORETOMAXIMIZED)
                            ? SW_SHOWMAXIMIZED
                            : SW_SHOWNORMAL;
  }
  RegSetKeyValue(HKEY_CURRENT_USER, kSettingsKey, kPlacementValue, REG_BINARY,
                 &placement, sizeof(placement));
}

// static
LRESULT CALLBACK Win32Window::WndProc(HWND const window,
                                      UINT const message,
                                      WPARAM const wparam,
                                      LPARAM const lparam) noexcept {
  if (message == WM_NCCREATE) {
    auto window_struct = reinterpret_cast<CREATESTRUCT*>(lparam);
    SetWindowLongPtr(window, GWLP_USERDATA,
                     reinterpret_cast<LONG_PTR>(window_struct->lpCreateParams));

    auto that = static_cast<Win32Window*>(window_struct->lpCreateParams);
    that->window_handle_ = window;
  } else if (Win32Window* that = GetThisFromHandle(window)) {
    return that->MessageHandler(window, message, wparam, lparam);
  }

  return DefWindowProc(window, message, wparam, lparam);
}

LRESULT
Win32Window::MessageHandler(HWND hwnd,
                            UINT const message,
                            WPARAM const wparam,
                            LPARAM const lparam) noexcept {
  switch (message) {
    case WM_CLOSE:
      SavePlacement();
      break;  // DefWindowProc destroys the window

    case WM_DESTROY:
      window_handle_ = nullptr;
      Destroy();
      if (quit_on_close_) {
        PostQuitMessage(0);
      }
      return 0;

    case WM_GETMINMAXINFO: {
      // Minimum client size in logical pixels, plus the frame, at this DPI.
      UINT dpi = GetDpiForWindow(hwnd);
      RECT frame = {0, 0, Scale(min_size_.width, dpi / 96.0),
                    Scale(min_size_.height, dpi / 96.0)};
      AdjustWindowRectExForDpi(&frame, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);
      auto info = reinterpret_cast<MINMAXINFO*>(lparam);
      info->ptMinTrackSize.x = frame.right - frame.left;
      info->ptMinTrackSize.y = frame.bottom - frame.top;
      return 0;
    }

    case WM_DPICHANGED: {
      auto newRectSize = reinterpret_cast<RECT*>(lparam);
      LONG newWidth = newRectSize->right - newRectSize->left;
      LONG newHeight = newRectSize->bottom - newRectSize->top;

      SetWindowPos(hwnd, nullptr, newRectSize->left, newRectSize->top, newWidth,
                   newHeight, SWP_NOZORDER | SWP_NOACTIVATE);

      return 0;
    }

    case WM_ERASEBKGND: {
      RECT rect;
      GetClientRect(hwnd, &rect);
      FillRect(reinterpret_cast<HDC>(wparam), &rect, background_);
      return 1;
    }

    case WM_SIZE: {
      RECT rect = GetClientArea();
      if (child_content_ != nullptr) {
        MoveWindow(child_content_, rect.left, rect.top, rect.right - rect.left,
                   rect.bottom - rect.top, TRUE);
      }
      return 0;
    }

    case WM_ACTIVATE:
      if (child_content_ != nullptr) {
        SetFocus(child_content_);
      }
      return 0;

    case WM_SETTINGCHANGE:
    case WM_DWMCOLORIZATIONCOLORCHANGED:
      ApplySystemChrome();  // no-op once the app has set its theme
      break;
  }

  return DefWindowProc(window_handle_, message, wparam, lparam);
}

void Win32Window::Destroy() {
  OnDestroy();

  if (window_handle_) {
    DestroyWindow(window_handle_);
    window_handle_ = nullptr;
  }
  if (g_active_window_count == 0) {
    WindowClassRegistrar::GetInstance()->UnregisterWindowClass();
  }
}

Win32Window* Win32Window::GetThisFromHandle(HWND const window) noexcept {
  return reinterpret_cast<Win32Window*>(
      GetWindowLongPtr(window, GWLP_USERDATA));
}

void Win32Window::SetChildContent(HWND content) {
  child_content_ = content;
  SetParent(content, window_handle_);
  RECT frame = GetClientArea();

  MoveWindow(content, frame.left, frame.top, frame.right - frame.left,
             frame.bottom - frame.top, true);

  SetFocus(child_content_);
}

RECT Win32Window::GetClientArea() {
  RECT frame;
  GetClientRect(window_handle_, &frame);
  return frame;
}

HWND Win32Window::GetHandle() {
  return window_handle_;
}

void Win32Window::SetQuitOnClose(bool quit_on_close) {
  quit_on_close_ = quit_on_close;
}

bool Win32Window::OnCreate() {
  return true;
}

void Win32Window::OnDestroy() {}
