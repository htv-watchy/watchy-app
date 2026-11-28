import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import 'package:flutter/widgets.dart';

/// [key] with the platform's command modifier: Ctrl on Windows and Linux, Cmd on macOS.
SingleActivator commandKey(LogicalKeyboardKey key, {TargetPlatform? platform}) {
  final mac = (platform ?? defaultTargetPlatform) == TargetPlatform.macOS;
  return SingleActivator(key, control: !mac, meta: mac);
}

/// The Shell's keyboard shortcuts (Ctrl on Windows/Linux, Cmd on macOS):
/// R or F5 refresh, comma opens Settings, 1 and 2 switch to Home and Guide.
Map<ShortcutActivator, VoidCallback> shellShortcuts({
  required VoidCallback refresh,
  required VoidCallback settings,
  required ValueChanged<int> tab,
  TargetPlatform? platform,
}) =>
    {
      commandKey(LogicalKeyboardKey.keyR, platform: platform): refresh,
      const SingleActivator(LogicalKeyboardKey.f5): refresh,
      commandKey(LogicalKeyboardKey.comma, platform: platform): settings,
      commandKey(LogicalKeyboardKey.digit1, platform: platform): () => tab(0),
      commandKey(LogicalKeyboardKey.digit2, platform: platform): () => tab(1),
    };
