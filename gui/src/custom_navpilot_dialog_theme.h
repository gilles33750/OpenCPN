// Shared dialog chrome for OpenCPN/NavPilot. Preserve data-dependent colours,
// native compound controls, HTML contents and chart rendering.
#ifndef CUSTOM_NAVPILOT_DIALOG_THEME_H
#define CUSTOM_NAVPILOT_DIALOG_THEME_H

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/grid.h>
#include <wx/dataview.h>
#include <wx/hyperlink.h>
#include <wx/tglbtn.h>
#include <wx/bookctrl.h>
#include <wx/treectrl.h>
#include <wx/settings.h>
#include "custom_navpilot_theme.h"
#include "custom_navpilot_controls.h"

extern ColorScheme global_color_scheme;

namespace navpilot_theme {
inline void Bold(wxWindow* win) {
  wxFont font = win->GetFont();
  if (font.IsOk()) {
    font.SetWeight(wxFONTWEIGHT_BOLD);
    win->SetFont(font);
  }
}

inline void ApplyDialogControl(wxWindow* win, bool dim) {
  if (!win) return;
  const wxColour background = Background(dim);
  const wxColour tile = Tile(dim);
  const wxColour text = Text(dim);
  if (auto* grid = dynamic_cast<wxGrid*>(win)) {
    grid->SetDefaultCellBackgroundColour(tile);
    grid->SetDefaultCellTextColour(text);
    grid->SetLabelBackgroundColour(background);
    grid->SetLabelTextColour(text);
    grid->SetGridLineColour(Highlight(dim));
    grid->Refresh(false);
    return;
  }
  if (dynamic_cast<wxChoice*>(win) || dynamic_cast<wxComboBox*>(win)) return;
  if (dynamic_cast<wxButton*>(win) || dynamic_cast<wxToggleButton*>(win)) {
    win->SetBackgroundColour(Highlight(dim));
    win->SetForegroundColour(text);
    Bold(win);
    win->Refresh(false);
    return;
  }
  if (auto* link = dynamic_cast<wxHyperlinkCtrl*>(win)) {
    link->SetBackgroundColour(background);
    link->SetNormalColour(Accent(dim));
    link->SetVisitedColour(Accent(dim));
    link->SetHoverColour(text);
    return;
  }
  if (dynamic_cast<wxTextCtrl*>(win) || dynamic_cast<wxListCtrl*>(win) ||
      dynamic_cast<wxListBox*>(win) || dynamic_cast<wxTreeCtrl*>(win) ||
      dynamic_cast<wxDataViewCtrl*>(win)) {
    win->SetBackgroundColour(tile);
    win->SetForegroundColour(text);
    return;
  }
  if (dynamic_cast<wxStaticText*>(win) || dynamic_cast<wxCheckBox*>(win) ||
      dynamic_cast<wxRadioButton*>(win) || dynamic_cast<wxStaticBox*>(win)) {
    win->SetForegroundColour(text);
    win->SetBackgroundColour(background);
    Bold(win);
  } else if (dynamic_cast<wxDialog*>(win) || dynamic_cast<wxPanel*>(win) ||
             dynamic_cast<wxBookCtrlBase*>(win)) {
    win->SetBackgroundColour(background);
    win->SetForegroundColour(text);
  } else if (dynamic_cast<wxControl*>(win)) {
    // Let other controls (date pickers, colour pickers, HTML etc.) keep their
    // platform theme rather than making their internals unreadable.
    return;
  }
  for (auto* child : win->GetChildren()) ApplyDialogControl(child, dim);
}
#ifdef __WXMSW__
inline void ApplyWindowCaption(wxWindow* win, bool dim) {
  if (!win || !win->IsTopLevel() || !win->GetHandle()) return;
  // Windows 11 supports caption colours; older Windows versions ignore
  // unsupported DWM attributes. Preserve native close/resize/system menu.
  using SetDwmAttribute = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
  static HMODULE dwm = ::LoadLibraryW(L"dwmapi.dll");
  static auto set = dwm ? reinterpret_cast<SetDwmAttribute>(
      ::GetProcAddress(dwm, "DwmSetWindowAttribute")) : nullptr;
  if (!set) return;
  const HWND hwnd = reinterpret_cast<HWND>(win->GetHandle());
  const BOOL dark = TRUE;
  set(hwnd, 20, &dark, sizeof(dark));
  const COLORREF caption = Rgb(Background(dim));
  const COLORREF text = Rgb(Text(dim));
  set(hwnd, 35, &caption, sizeof(caption));
  set(hwnd, 36, &text, sizeof(text));
}
#endif
inline void ApplyDialog(wxWindow* win, ColorScheme scheme) {
#ifdef __WXMSW__
  ApplyWindowCaption(win, Dim(scheme));
  ApplyDialogControl(win, Dim(scheme));
  win->Layout();
  win->Refresh(false);
#endif
}
inline void ApplyNativeMenu(wxMenu* menu, ColorScheme scheme) {
#ifdef __WXMSW__
  if (!menu) return;
  const bool dim = Dim(scheme);
  const wxFont font = MenuFont(wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT));
  for (auto* item : menu->GetMenuItems()) {
    if (!item->IsSeparator()) {
      item->SetFont(font);
      item->SetBackgroundColour(Background(dim));
      item->SetTextColour(Text(dim));
    }
    if (item->GetSubMenu()) ApplyNativeMenu(item->GetSubMenu(), scheme);
  }
#endif
}
}  // namespace navpilot_theme
#endif
