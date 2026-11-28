#include "flutter_window.h"

#include <flutter/standard_method_codec.h>

#include <optional>

#include "flutter/generated_plugin_registrant.h"

namespace {

// 0xAARRGGBB from Dart (Color.toARGB32) to a COLORREF (0x00BBGGRR).
std::optional<COLORREF> ColorArg(const flutter::EncodableMap& args,
                                 const char* key) {
  auto it = args.find(flutter::EncodableValue(key));
  if (it == args.end()) {
    return std::nullopt;
  }
  int64_t argb;
  if (auto v32 = std::get_if<int32_t>(&it->second)) {
    argb = static_cast<uint32_t>(*v32);
  } else if (auto v64 = std::get_if<int64_t>(&it->second)) {
    argb = *v64;
  } else {
    return std::nullopt;
  }
  return RGB((argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF);
}

bool BoolArg(const flutter::EncodableMap& args, const char* key) {
  auto it = args.find(flutter::EncodableValue(key));
  if (it == args.end()) {
    return false;
  }
  auto v = std::get_if<bool>(&it->second);
  return v && *v;
}

}  // namespace

FlutterWindow::FlutterWindow(const flutter::DartProject& project)
    : project_(project) {}

FlutterWindow::~FlutterWindow() {}

bool FlutterWindow::OnCreate() {
  if (!Win32Window::OnCreate()) {
    return false;
  }

  RECT frame = GetClientArea();

  // The size here must match the window dimensions to avoid unnecessary surface
  // creation / destruction in the startup path.
  flutter_controller_ = std::make_unique<flutter::FlutterViewController>(
      frame.right - frame.left, frame.bottom - frame.top, project_);
  // Ensure that basic setup of the controller was successful.
  if (!flutter_controller_->engine() || !flutter_controller_->view()) {
    return false;
  }
  RegisterPlugins(flutter_controller_->engine());

  channel_ = std::make_unique<flutter::MethodChannel<flutter::EncodableValue>>(
      flutter_controller_->engine()->messenger(), "tech.fenna.watchy/window",
      &flutter::StandardMethodCodec::GetInstance());
  channel_->SetMethodCallHandler([this](const auto& call, auto result) {
    HandleWindowCall(call, std::move(result));
  });

  SetChildContent(flutter_controller_->view()->GetNativeWindow());

  flutter_controller_->engine()->SetNextFrameCallback([&]() {
    this->Show();
  });

  // Flutter can complete the first frame before the "show window" callback is
  // registered. The following call ensures a frame is pending to ensure the
  // window is shown. It is a no-op if the first frame hasn't completed yet.
  flutter_controller_->ForceRedraw();

  return true;
}

void FlutterWindow::HandleWindowCall(
    const flutter::MethodCall<flutter::EncodableValue>& call,
    std::unique_ptr<flutter::MethodResult<flutter::EncodableValue>> result) {
  const auto* args = std::get_if<flutter::EncodableMap>(call.arguments());
  const std::string& method = call.method_name();
  if (method == "setChrome" && args) {
    auto caption = ColorArg(*args, "caption");
    auto text = ColorArg(*args, "text");
    auto border = ColorArg(*args, "border");
    if (!caption || !text || !border) {
      result->Error("bad_args", "caption, text and border are ARGB ints");
      return;
    }
    SetChrome(BoolArg(*args, "dark"), *caption, *text, *border);
    result->Success();
  } else if (method == "toggleFullscreen") {
    SetFullscreen(!IsFullscreen());
    result->Success(flutter::EncodableValue(IsFullscreen()));
  } else if (method == "setFullscreen" && args) {
    SetFullscreen(BoolArg(*args, "on"));
    result->Success(flutter::EncodableValue(IsFullscreen()));
  } else if (method == "isFullscreen") {
    result->Success(flutter::EncodableValue(IsFullscreen()));
  } else {
    result->NotImplemented();
  }
}

void FlutterWindow::OnDestroy() {
  channel_ = nullptr;
  if (flutter_controller_) {
    flutter_controller_ = nullptr;
  }

  Win32Window::OnDestroy();
}

LRESULT
FlutterWindow::MessageHandler(HWND hwnd, UINT const message,
                              WPARAM const wparam,
                              LPARAM const lparam) noexcept {
  // Give Flutter, including plugins, an opportunity to handle window messages.
  if (flutter_controller_) {
    std::optional<LRESULT> result =
        flutter_controller_->HandleTopLevelWindowProc(hwnd, message, wparam,
                                                      lparam);
    if (result) {
      return *result;
    }
  }

  switch (message) {
    case WM_FONTCHANGE:
      flutter_controller_->engine()->ReloadSystemFonts();
      break;
  }

  return Win32Window::MessageHandler(hwnd, message, wparam, lparam);
}
