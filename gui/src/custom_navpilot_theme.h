// Shared Windows chrome palette for the custom OpenCPN/NavPilot edition.
// Chart colours and safety-related symbol colours are not changed.
#ifndef CUSTOM_NAVPILOT_THEME_H
#define CUSTOM_NAVPILOT_THEME_H

#include <wx/colour.h>
#include <wx/font.h>

namespace navpilot_theme {
inline bool Dim(ColorScheme cs) {
  return cs == GLOBAL_COLOR_SCHEME_DUSK ||
         cs == GLOBAL_COLOR_SCHEME_NIGHT ||
         cs == GLOBAL_COLOR_SCHEME_NIGHT_HICON;
}
inline wxColour Background(bool dim) {
  return dim ? wxColour(21, 27, 43) : wxColour(30, 43, 68);
}
inline wxColour Highlight(bool dim) {
  return dim ? wxColour(39, 51, 72) : wxColour(49, 72, 105);
}
inline wxColour Tile(bool dim) {
  return dim ? wxColour(29, 38, 55) : wxColour(40, 58, 85);
}
inline wxColour Text(bool dim) {
  return dim ? wxColour(180, 191, 210) : wxColour(247, 249, 253);
}
inline wxColour Muted(bool dim) {
  return dim ? wxColour(99, 110, 128) : wxColour(153, 167, 187);
}
inline wxColour Accent(bool dim) {
  return dim ? wxColour(88, 125, 172) : wxColour(100, 173, 242);
}
inline wxColour Inactive(bool dim) {
  return dim ? wxColour(160, 83, 91) : wxColour(247, 126, 128);
}
inline wxColour Follow(bool dim) {
  return dim ? wxColour(75, 141, 103) : wxColour(86, 204, 139);
}
inline wxFont MenuFont(const wxFont& original) {
  wxFont font(original);
  font.SetPointSize(wxMax(11, font.GetPointSize()));
  font.SetWeight(wxFONTWEIGHT_BOLD);
  return font;
}
}  // namespace navpilot_theme
#endif
