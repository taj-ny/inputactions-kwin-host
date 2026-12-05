# InputActions² KWin Host
Hosts [InputActions²](https://codeberg.org/taj_ny/inputactions2) inside KWin through a plugin for reliable input event filtering and emission inside the
compositor.

This approach also allows for easy desktop environment integration, but that is out of scope for this project. It will be implemented in
[InputActions² KWin Desktop](https://codeberg.org/taj_ny/inputactions-kwin-desktop), a plugin for your KWin plugin!

# Dependencies
- [InputActions²](https://codeberg.org/taj_ny/inputactions2)
- KWin
- Qt 6
    - Widgets (blame KWin, this project doesn't even need that)
- Probably some other shit as well but the project builds on my system with just these, thank you Nix for handling that for me