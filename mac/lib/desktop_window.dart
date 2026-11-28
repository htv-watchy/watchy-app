import 'dart:io' show Platform;
import 'package:flutter/foundation.dart' show kIsWeb, mapEquals;
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'ui.dart';

/// The Windows runner's window channel (windows/runner/flutter_window.cpp).
const windowChannel = MethodChannel('tech.fenna.watchy/window');

/// Whether this build's runner answers [windowChannel]. Windows only for now.
bool get hasWindowChannel => !kIsWeb && Platform.isWindows;

/// The title bar for a palette: caption and window background in `bg`, title in `text`,
/// the 1 px window border in `stroke`. Colours are ARGB ints (Color.toARGB32).
Map<String, Object> windowChrome(WatchyColors c, Brightness brightness) => {
      'dark': brightness == Brightness.dark,
      'caption': c.bg.toARGB32(),
      'text': c.text.toARGB32(),
      'border': c.stroke.toARGB32(),
    };

/// Toggles borderless full screen. No-op where the runner has no window channel.
Future<void> toggleFullscreen() async {
  if (!hasWindowChannel) return;
  try {
    await windowChannel.invokeMethod<bool>('toggleFullscreen');
  } on MissingPluginException catch (_) {}
}

/// App-wide window behaviour on desktop: keeps the native title bar in step with the
/// app's theme, and F11 / Alt+Enter toggle full screen. Sits in MaterialApp.builder.
class DesktopWindow extends StatefulWidget {
  final Widget child;
  /// Sends the chrome; tests swap it. Defaults to [windowChannel] on Windows, nothing elsewhere.
  final Future<void> Function(Map<String, Object> chrome)? setChrome;
  /// Toggles full screen; tests swap it.
  final VoidCallback? onFullscreen;
  const DesktopWindow({super.key, required this.child, this.setChrome, this.onFullscreen});

  @override
  State<DesktopWindow> createState() => _DesktopWindowState();
}

class _DesktopWindowState extends State<DesktopWindow> {
  Map<String, Object>? _sent;

  @override
  void didChangeDependencies() {
    super.didChangeDependencies();
    final chrome = windowChrome(WatchyColors.of(context), Theme.of(context).brightness);
    if (mapEquals(chrome, _sent)) return;
    _sent = chrome;
    final send = widget.setChrome ?? (hasWindowChannel ? (m) => windowChannel.invokeMethod<void>('setChrome', m) : null);
    send?.call(chrome).catchError((Object _) {});
  }

  @override
  Widget build(BuildContext context) {
    final fullscreen = widget.onFullscreen ?? (hasWindowChannel ? toggleFullscreen : null);
    if (fullscreen == null) return widget.child;
    return CallbackShortcuts(
      bindings: {
        const SingleActivator(LogicalKeyboardKey.f11): fullscreen,
        const SingleActivator(LogicalKeyboardKey.enter, alt: true): fullscreen,
      },
      child: widget.child,
    );
  }
}
