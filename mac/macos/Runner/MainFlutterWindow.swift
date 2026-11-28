import Cocoa
import FlutterMacOS

class MainFlutterWindow: NSWindow {
  override func awakeFromNib() {
    let flutterViewController = FlutterViewController()
    let windowFrame = self.frame
    self.contentViewController = flutterViewController
    self.setFrame(windowFrame, display: true)

    // Title bar: no title text, and the bar takes the page colour (set from Flutter, see
    // lib/desktop_menu.dart WindowChrome), so the traffic lights sit on the app.
    self.titleVisibility = .hidden
    self.titlebarAppearsTransparent = true
    self.backgroundColor = NSColor(srgbRed: 0x0A / 255, green: 0x0F / 255, blue: 0x16 / 255, alpha: 1)
    self.collectionBehavior.insert(.fullScreenPrimary)
    self.minSize = NSSize(width: 480, height: 600)

    let channel = FlutterMethodChannel(name: "watchy/window", binaryMessenger: flutterViewController.engine.binaryMessenger)
    channel.setMethodCallHandler { [weak self] call, result in
      guard let self = self else { return result(nil) }
      switch call.method {
      case "setTitleBar":
        if let args = call.arguments as? [String: Any], let argb = args["color"] as? Int {
          let v = UInt32(truncatingIfNeeded: argb)
          self.backgroundColor = NSColor(
            srgbRed: CGFloat((v >> 16) & 0xFF) / 255, green: CGFloat((v >> 8) & 0xFF) / 255,
            blue: CGFloat(v & 0xFF) / 255, alpha: 1)
          // The window appearance is left alone: Flutter reads the system light/dark setting from it.
        }
        result(nil)
      case "toggleFullScreen":
        self.toggleFullScreen(nil)
        result(nil)
      default:
        result(FlutterMethodNotImplemented)
      }
    }

    RegisterGeneratedPlugins(registry: flutterViewController)

    super.awakeFromNib()
  }
}
