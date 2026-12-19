# InputActions² KWin Host
Hosts [InputActions²](https://github.com/taj-ny/inputactions2) inside KWin through a plugin for reliable input event filtering and emission inside the
compositor. Now you can have plugins for your KWin plugin!

Desktop environment integration is out of scope for this project, it will be done in a plugin.

# Dependencies
- [InputActions²](https://github.com/taj-ny/inputactions2)
- KWin
- Qt 6
    - Core
    - Widgets (blame KWin, this project doesn't even need that)
- Probably some other shit as well but the project builds on my system with just these, thank you Nix for handling that for me