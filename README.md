# DesktopCat 🐈

A tiny pixel cat that lives on your desktop. It walks above the Dock or taskbar, naps, watches your cursor and wears hats.

![Cats and hats](preview.png)

## Features

- 5 cats: Cream, Orange, White, Gray, Black
- 10 hats: Princess, Knitted, Bonnet, Frog and six Candy colors, or no hat at all
- Can be placed anywhere on the screen
- Plays with your cursor like a cat toy
- Three sizes
- Remembers your cat, hat and size

## Install

### Windows 10/11 (64-bit)

1. Download [`DesktopCat.exe`](DesktopCat.exe) and put it in a permanent folder.
2. Double-click it.
3. The app is not code-signed, so Windows may show a warning. Choose **More info → Run anyway**.

To start it with Windows, press `Win + R`, enter `shell:startup` and put a shortcut to the app there.

### macOS

Requires the Xcode Command Line Tools (`xcode-select --install`).

1. Download [`DesktopCat.swift`](DesktopCat.swift) and [`build_app.sh`](build_app.sh) into the same folder.
2. Run in that folder:

   ```bash
   bash build_app.sh
   ```

The app is installed to `~/Applications/DesktopCat.app` and starts right away. To open it at login, add it in **System Settings → General → Login Items**.

## Controls

| Action | Result |
| --- | --- |
| Click | Pet the cat |
| Drag | Place it anywhere |
| Shake the cursor low, in front of the cat | The cat pounces on it |
| Right-click, or the menu bar / tray icon | Open the menu |

## Uninstall

Choose **Quit** in the menu, then:

- **Windows:** delete `DesktopCat.exe` and its startup shortcut.
- **macOS:** run `rm -rf ~/Applications/DesktopCat.app`.
