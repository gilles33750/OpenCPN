// Contrast for navigation symbols only. Leave chart palettes and dimensions
// native; retain the distinct normal, low-accuracy and alert states.
#ifndef CUSTOM_NAVPILOT_NIGHT_SYMBOLS_H
#define CUSTOM_NAVPILOT_NIGHT_SYMBOLS_H
#include <wx/colour.h>
#include <wx/image.h>
#include <algorithm>
extern ColorScheme global_color_scheme;
namespace navpilot_symbols {
inline bool Night(ColorScheme scheme) {
  return scheme == GLOBAL_COLOR_SCHEME_NIGHT ||
         scheme == GLOBAL_COLOR_SCHEME_NIGHT_HICON;
}
inline wxColour Red() { return wxColour(255, 36, 36); }
inline wxColour Yellow() { return wxColour(255, 230, 48); }
inline wxColour Green() { return wxColour(82, 255, 65); }
inline wxColour CachedGreen() { return wxColour(190, 255, 48); }
inline wxColour Teal() { return wxColour(35, 241, 224); }
inline wxColour Grey() { return wxColour(185, 197, 207); }
// Work on a separate night bitmap, preserving its original dimensions,
// transparency and dark outline. Keep neutral details on coloured icons.
inline void BrightenImage(wxImage& image, const wxColour& accent,
                          bool monochrome = false) {
  if (!image.IsOk()) return;
  for (int y=0; y<image.GetHeight(); ++y) {
    for (int x=0; x<image.GetWidth(); ++x) {
      if (image.IsTransparent(x,y)) continue;
      const int r=image.GetRed(x,y), g=image.GetGreen(x,y), b=image.GetBlue(x,y);
      const int hi=std::max(r,std::max(g,b)), lo=std::min(r,std::min(g,b));
      if (hi < 32 || (!monochrome && hi-lo < 24)) continue;
      const double brightness=std::min(1.0, hi/150.0);
      image.SetRGB(x,y,static_cast<unsigned char>(accent.Red()*brightness),
                       static_cast<unsigned char>(accent.Green()*brightness),
                       static_cast<unsigned char>(accent.Blue()*brightness));
    }
  }
}
} // namespace navpilot_symbols
#endif
