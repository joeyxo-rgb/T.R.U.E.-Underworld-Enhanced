# Third-party code in TruAchievements

Bundled under `src/third_party/` so the extra builds from this repository without downloading anything.

| Folder | What | Source | Licence |
|---|---|---|---|
| `imgui/` | Dear ImGui 1.91.5 (core + `backends/imgui_impl_dx9.*`, `backends/imgui_impl_win32.*`) | https://github.com/ocornut/imgui, tag `v1.91.5` | MIT (`imgui/LICENSE.txt`) |
| `miniz/` | miniz `miniz_tinfl.c/.h` decompressor and the headers it includes (used to read the optional user-provided Xbox 360 Title Update PE at runtime) | https://github.com/richgel999/miniz | MIT (`miniz/LICENSE`) |

The upstream files and licence texts are unchanged. TruAchievements embeds no game data, icons, sound or other
assets; the optional menu font is read at runtime from the player's own game files, and the optional achievement
icons and Title Update are read at runtime from files the player already owns.
