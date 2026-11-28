#ifndef RUNNER_WIN32_WINDOW_H_
#define RUNNER_WIN32_WINDOW_H_

#include <windows.h>

#include <functional>
#include <memory>
#include <string>

// The Watchy top-level window: an Ice-coloured title bar and border, a minimum
// size, the last position restored on launch, and full screen.
class Win32Window {
 public:
  struct Size {
    unsigned int width;
    unsigned int height;
    Size(unsigned int width, unsigned int height)
        : width(width), height(height) {}
  };

  // Window class name, also used by main.cpp to find a running instance.
  static constexpr const wchar_t* kClassName = L"WATCHY_WINDOW";

  Win32Window();
  virtual ~Win32Window();

  // Creates the window hidden, at its saved placement or centred on the
  // primary monitor at |size| logical pixels. Show() displays it.
  bool Create(const std::wstring& title, const Size& size, const Size& min_size);

  // Shows the window for the first time (restoring a saved maximised state).
  bool Show();

  void Destroy();

  void SetChildContent(HWND content);

  HWND GetHandle();

  void SetQuitOnClose(bool quit_on_close);

  RECT GetClientArea();

  // DWMWA_COLOR_DEFAULT: the system's own border colour.
  static constexpr COLORREF kDefaultBorder = 0xFFFFFFFF;

  // Title bar colours (Windows 11; Windows 10 only applies |dark|).
  // Colours are 0x00BBGGRR (COLORREF), or kDefaultBorder for |border|.
  void SetChrome(bool dark, COLORREF caption, COLORREF text, COLORREF border);

  // Borderless full screen on the window's monitor.
  void SetFullscreen(bool fullscreen);
  bool IsFullscreen() const { return fullscreen_; }

 protected:
  virtual LRESULT MessageHandler(HWND window,
                                 UINT const message,
                                 WPARAM const wparam,
                                 LPARAM const lparam) noexcept;

  virtual bool OnCreate();

  virtual void OnDestroy();

 private:
  friend class WindowClassRegistrar;

  static LRESULT CALLBACK WndProc(HWND const window,
                                  UINT const message,
                                  WPARAM const wparam,
                                  LPARAM const lparam) noexcept;

  static Win32Window* GetThisFromHandle(HWND const window) noexcept;

  // Before the app sets its own chrome: follow the Windows light/dark setting
  // with the Ice palette, so the first frame never flashes white.
  void ApplySystemChrome();
  void ApplyChrome();
  void SavePlacement();

  bool quit_on_close_ = false;

  HWND window_handle_ = nullptr;

  HWND child_content_ = nullptr;

  Size min_size_{0, 0};
  int show_command_ = SW_SHOWNORMAL;

  bool app_chrome_ = false;
  bool dark_ = true;
  COLORREF caption_ = RGB(0x0A, 0x0F, 0x16);
  COLORREF text_ = RGB(0xEE, 0xF4, 0xFA);
  COLORREF border_ = kDefaultBorder;
  HBRUSH background_ = nullptr;

  bool fullscreen_ = false;
  LONG_PTR saved_style_ = 0;
  WINDOWPLACEMENT saved_placement_{sizeof(WINDOWPLACEMENT)};
};

#endif  // RUNNER_WIN32_WINDOW_H_
