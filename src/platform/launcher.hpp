// Start-up screen of the port (not in the original game): choose the original maps or the redrawn
// ones, tick the CRT filter if wanted, then start. Drawn with the game's own fonts and window style, but entirely outside the
// game's memory, so the game itself starts exactly as before.
#pragma once

#include <optional>

namespace conflict {

namespace ega { class Ega; }
class Host;
struct Assets;

enum class MapStyle { Original, Redrawn };

// Shows the launcher until Enter (returns the map choice) or Esc (returns nothing: quit). The CRT
// filter tick switches Host::set_crt() at once, so it can be tried on the launcher itself.
std::optional<MapStyle> run_launcher(Host& host, ega::Ega& screen, const Assets& assets,
                                     MapStyle initial = MapStyle::Original);

}  // namespace conflict
