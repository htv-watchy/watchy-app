#include <flutter/dart_project.h>
#include <flutter/flutter_view_controller.h>
#include <shobjidl.h>
#include <windows.h>

#include "flutter_window.h"
#include "utils.h"

namespace {

// Taskbar identity, shared with the installer's shortcuts (installer.iss).
constexpr const wchar_t kAppUserModelId[] = L"Watchy.Desktop";
constexpr const wchar_t kInstanceMutex[] = L"Local\\Watchy.SingleInstance";

// Brings an already running Watchy to the front. Returns false if none.
bool ActivateRunningInstance() {
  HWND existing = FindWindow(Win32Window::kClassName, nullptr);
  if (!existing) {
    return false;
  }
  if (IsIconic(existing)) {
    ShowWindow(existing, SW_RESTORE);
  }
  SetForegroundWindow(existing);
  return true;
}

}  // namespace

int APIENTRY wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE prev,
                      _In_ wchar_t *command_line, _In_ int show_command) {
  // One Watchy at a time: a second launch focuses the first window.
  HANDLE mutex = CreateMutex(nullptr, TRUE, kInstanceMutex);
  if (mutex && GetLastError() == ERROR_ALREADY_EXISTS &&
      ActivateRunningInstance()) {
    CloseHandle(mutex);
    return EXIT_SUCCESS;
  }

  // Attach to console when present (e.g., 'flutter run') or create a
  // new console when running with a debugger.
  if (!::AttachConsole(ATTACH_PARENT_PROCESS) && ::IsDebuggerPresent()) {
    CreateAndAttachConsole();
  }

  // Initialize COM, so that it is available for use in the library and/or
  // plugins.
  ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  ::SetCurrentProcessExplicitAppUserModelID(kAppUserModelId);

  flutter::DartProject project(L"data");

  std::vector<std::string> command_line_arguments =
      GetCommandLineArguments();

  project.set_dart_entrypoint_arguments(std::move(command_line_arguments));

  // Opens 16:9 at 1280x720 (fitted to the work area and centred) unless a saved
  // placement exists. Below 720x540 the layout has no room; 1100 wide or less
  // the app uses its tablet layout.
  FlutterWindow window(project);
  if (!window.Create(L"Watchy", Win32Window::Size(1280, 720),
                     Win32Window::Size(720, 540))) {
    return EXIT_FAILURE;
  }
  window.SetQuitOnClose(true);

  ::MSG msg;
  while (::GetMessage(&msg, nullptr, 0, 0)) {
    ::TranslateMessage(&msg);
    ::DispatchMessage(&msg);
  }

  ::CoUninitialize();
  if (mutex) {
    CloseHandle(mutex);
  }
  return EXIT_SUCCESS;
}
