// Windows-native event handling with NavPilot-drawn chrome.
// Original settings pages, child windows and wx command IDs are retained.
#ifndef CUSTOM_NAVPILOT_CONTROLS_H
#define CUSTOM_NAVPILOT_CONTROLS_H
#include <wx/wx.h>
#include <wx/notebook.h>
#include <wx/listbook.h>
#include "custom_navpilot_book_fwd.h"
#include "custom_navpilot_theme.h"
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#include <wx/simplebook.h>
#include <wx/wrapsizer.h>
#include <vector>
#endif
extern ColorScheme global_color_scheme;
namespace navpilot_theme {
#ifdef __WXMSW__
inline COLORREF Rgb(const wxColour& c) {
  return RGB(c.Red(), c.Green(), c.Blue());
}
class DialogButton : public wxButton {
public:
  DialogButton(wxWindow* parent, wxWindowID id,
               const wxString& label = wxEmptyString,
               const wxPoint& pos = wxDefaultPosition,
               const wxSize& size = wxDefaultSize, long style = 0,
               const wxValidator& validator = wxDefaultValidator,
               const wxString& name = wxASCII_STR(wxButtonNameStr))
      : wxButton(parent, id, label, pos, size, style, validator, name) {
    wxFont font = GetFont();
    if (font.IsOk()) {
      font.SetPointSize(wxMax(10, font.GetPointSize()));
      font.SetWeight(wxFONTWEIGHT_BOLD);
      SetFont(font);
    }
    MakeOwnerDrawn();
    Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) {
      hovered_ = true; Refresh(false); e.Skip();
    });
    Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& e) {
      hovered_ = false; Refresh(false); e.Skip();
    });
  }
  void ConfigureTab(int icon, bool primary) {
    tab_ = true; primary_ = primary; icon_ = icon;
    const wxSize text = GetTextExtent(GetLabelText());
    SetMinSize(wxSize(wxMax(FromDIP(primary ? 80 : 64), text.x + FromDIP(22)),
                      FromDIP(primary ? 58 : 34)));
  }
  void SetTabSelected(bool selected) {
    selected_ = selected; Refresh(false);
  }
  bool MSWOnDraw(WXDRAWITEMSTRUCT* item) override {
    // Preserve native bitmap/auth buttons' image placement and behavior.
    if (!tab_ && GetBitmapLabel().IsOk())
      return wxButton::MSWOnDraw(item);
    auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(item);
    const HDC dc = dis->hDC;
    const RECT rc = dis->rcItem;
    const int saved = SaveDC(dc);
    const bool dim = Dim(global_color_scheme);
    const bool disabled = !IsEnabled() || (dis->itemState & ODS_DISABLED);
    const bool focused = (dis->itemState & ODS_FOCUS) != 0;
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const wxColour back = GetParent()->GetBackgroundColour();
    auto* top = dynamic_cast<wxTopLevelWindow*>(wxGetTopLevelParent(this));
    const bool active = selected_ || pressed ||
                        (!tab_ && top && top->GetDefaultItem() == this);
    const wxColour fill = disabled ? Tile(dim) :
        (active ? (dim ? wxColour(49, 73, 104) : wxColour(42, 91, 145)) :
         (hovered_ || focused ? Highlight(dim) : Tile(dim)));
    const wxColour fg = disabled ? Muted(dim) : Text(dim);
    HBRUSH bg = CreateSolidBrush(Rgb(back.IsOk() ? back : Background(dim)));
    FillRect(dc, &rc, bg); DeleteObject(bg);
    HBRUSH brush = CreateSolidBrush(Rgb(fill));
    SelectObject(dc, brush);
    SelectObject(dc, GetStockObject(NULL_PEN));
    const int round = FromDIP(12);
    RoundRect(dc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1,
              round, round);
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    DeleteObject(brush);
    if (focused && !disabled && !(dis->itemState & ODS_NOFOCUSRECT)) {
      HPEN pen = CreatePen(PS_SOLID, FromDIP(1), Rgb(Accent(dim)));
      SelectObject(dc, pen);
      RoundRect(dc, rc.left + 2, rc.top + 2, rc.right - 2, rc.bottom - 2,
                round, round);
      SelectObject(dc, GetStockObject(NULL_PEN));
      DeleteObject(pen);
    }
    HFONT font = reinterpret_cast<HFONT>(::SendMessage(
        reinterpret_cast<HWND>(GetHandle()), WM_GETFONT, 0, 0));
    if (font) SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, Rgb(fg));
    RECT label = rc;
    label.left += FromDIP(5); label.right -= FromDIP(5);
    if (primary_) {
      const int side = FromDIP(22);
      DrawIcon(dc, (rc.left + rc.right - side) / 2,
               rc.top + FromDIP(6), side, fg, icon_);
      label.top = rc.top + FromDIP(31);
    }
    const wxString title = GetLabelText();
    ::DrawTextW(dc, title.wc_str(), static_cast<int>(title.length()), &label,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS |
                DT_NOPREFIX);
    RestoreDC(dc, saved);
    return true;
  }
private:
  // Small original monochrome glyphs, drawn with the same line weight.
  static void DrawIcon(HDC dc, int x, int y, int side, wxColour colour, int id) {
    const int save = SaveDC(dc);
    HPEN pen = CreatePen(PS_SOLID, wxMax(1, side / 11), Rgb(colour));
    SelectObject(dc, pen);
    SelectObject(dc, GetStockObject(NULL_BRUSH));
    auto X = [&](int v) { return x + v * side / 24; };
    auto Y = [&](int v) { return y + v * side / 24; };
    auto line = [&](int a, int b, int c, int d) {
      MoveToEx(dc, X(a), Y(b), nullptr); LineTo(dc, X(c), Y(d));
    };
    auto box = [&](int a, int b, int c, int d) {
      RoundRect(dc, X(a), Y(b), X(c), Y(d), 3, 3);
    };
    auto dot = [&](int a, int b) {
      Ellipse(dc, X(a-2), Y(b-2), X(a+2), Y(b+2));
    };
    switch (id) {
      case 0: // Display
        box(2, 3, 22, 17); line(12, 17, 12, 21); line(7, 21, 17, 21); break;
      case 1: // Charts
        line(3,5,9,2); line(9,2,15,5); line(15,5,21,2);
        line(21,2,21,19); line(21,19,15,22); line(15,22,9,19);
        line(9,19,3,22); line(3,22,3,5); line(9,2,9,19);
        line(15,5,15,22); break;
      case 2: // Connections
        line(6,17,12,6); line(12,6,18,17); line(6,17,18,17);
        dot(12,5); dot(5,18); dot(19,18); break;
      case 3: // Ships
        line(12,2,20,16); line(20,16,12,22); line(12,22,4,16);
        line(4,16,12,2); line(12,4,12,19); break;
      case 4: // Settings
        line(5,3,5,21); line(12,3,12,21); line(19,3,19,21);
        line(2,8,8,8); line(9,16,15,16); line(16,10,22,10); break;
      default: // Plugins
        box(5,7,19,18); line(9,2,9,7); line(15,2,15,7);
        line(12,18,12,23); break;
    }
    RestoreDC(dc, save); DeleteObject(pen);
  }
  bool tab_ = false, primary_ = false, selected_ = false, hovered_ = false;
  int icon_ = -1;
};

// Reuse wxSimplebook's actual page management and existing wxBookCtrlEvent
// handlers. Only its controller (the tab strip) is changed.
class DialogBook : public wxSimplebook {
public:
  DialogBook(wxWindow* parent, wxWindowID id,
             const wxPoint& pos = wxDefaultPosition,
             const wxSize& size = wxDefaultSize, long style = 0,
             bool primary = false)
      : wxSimplebook(parent, id, pos, size, wxBORDER_NONE | wxTAB_TRAVERSAL),
        primary_(primary) {
    (void)style;
    m_bookctrl = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                             wxBORDER_NONE | wxTAB_TRAVERSAL);
    m_bookctrl->SetBackgroundColour(Background(Dim(global_color_scheme)));
    tabs_ = new wxWrapSizer(wxHORIZONTAL);
    m_bookctrl->SetSizer(tabs_);
    SetInternalBorder(FromDIP(6));
  }
  bool InsertPage(size_t i, wxWindow* page, const wxString& label,
                  bool select = false, int image = -1) override {
    if (i > GetPageCount() || !page) return false;
    // Inserting before the active page must preserve the actual selected
    // window, not merely its old integer index.
    const int old = m_selection;
    if (old >= 0 && static_cast<size_t>(old) >= i) ++m_selection;
    if (!wxSimplebook::InsertPage(i, page, label, select, image)) {
      m_selection = old; return false;
    }
    RebuildTabs(); return true;
  }
  bool SetPageText(size_t i, const wxString& text) override {
    if (!wxSimplebook::SetPageText(i, text)) return false;
    RebuildTabs(); return true;
  }
  bool DeleteAllPages() override {
    while (GetPageCount()) if (!DeletePage(GetPageCount()-1)) return false;
    return true;
  }
protected:
  wxWindow* DoRemovePage(size_t i) override {
    auto* win = wxSimplebook::DoRemovePage(i);
    if (win) RebuildTabs();
    return win;
  }
  wxBookCtrlEvent* CreatePageChangingEvent() const override {
    return new wxBookCtrlEvent(primary_ ? wxEVT_LISTBOOK_PAGE_CHANGING :
                                        wxEVT_NOTEBOOK_PAGE_CHANGING, GetId());
  }
  void MakeChangedEvent(wxBookCtrlEvent& event) override {
    event.SetEventType(primary_ ? wxEVT_LISTBOOK_PAGE_CHANGED :
                                  wxEVT_NOTEBOOK_PAGE_CHANGED);
  }
  void UpdateSelectedPage(size_t i) override {
    for (size_t j=0; j<buttons_.size(); ++j)
      buttons_[j]->SetTabSelected(i == j);
  }
  void DoSize() override {
    if (!m_bookctrl) return;
    wxBookCtrlBase::DoSize();
    m_bookctrl->Layout();
  }
private:
  void RebuildTabs() {
    if (!tabs_) return;
    tabs_->Clear(true); buttons_.clear();
    for (size_t i=0; i<GetPageCount(); ++i) {
      auto* button = new DialogButton(m_bookctrl, wxID_ANY, GetPageText(i));
      button->ConfigureTab(static_cast<int>(i), primary_);
      button->SetTabSelected(static_cast<int>(i) == GetSelection());
      button->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) {
        if (i < GetPageCount()) SetSelection(i);
      });
      tabs_->Add(button, 0, wxALL, FromDIP(3));
      buttons_.push_back(button);
    }
    m_bookctrl->InvalidateBestSize(); InvalidateBestSize();
    DoSize(); Refresh(false);
  }
  bool primary_ = false;
  wxWrapSizer* tabs_ = nullptr;
  std::vector<DialogButton*> buttons_;
};

// Keep wxStaticBox's layout and child clipping; remove only its native frame.
// Its own optimized paint routine calls this virtual foreground painter.
class DialogGroup : public wxStaticBox {
public:
  using wxStaticBox::wxStaticBox;
protected:
  void PaintForeground(wxDC& dc, const struct tagRECT&) override {
    wxFont font = GetFont();
    font.SetWeight(wxFONTWEIGHT_BOLD);
    dc.SetFont(font);
    dc.SetTextForeground(Text(Dim(global_color_scheme)));
    dc.SetBackgroundMode(wxTRANSPARENT);
    dc.DrawText(GetLabelText(), FromDIP(7), 0);
  }
};
class DialogGroupSizer : public wxStaticBoxSizer {
public:
  DialogGroupSizer(wxStaticBox* box, int orient) : wxStaticBoxSizer(box, orient) {}
  DialogGroupSizer(int orient, wxWindow* parent, const wxString& label = wxEmptyString)
      : wxStaticBoxSizer(new DialogGroup(parent, wxID_ANY, label), orient) {}
};
class DialogText : public wxTextCtrl {
public:
  DialogText(wxWindow* parent, wxWindowID id, const wxString& value = wxEmptyString,
             const wxPoint& pos = wxDefaultPosition,
             const wxSize& size = wxDefaultSize, long style = 0,
             const wxValidator& val = wxDefaultValidator,
             const wxString& name = wxASCII_STR(wxTextCtrlNameStr))
      : wxTextCtrl(parent, id, value, pos, size,
                   (style & ~wxBORDER_MASK) | wxBORDER_NONE, val, name) {}
};
#else
using DialogButton = wxButton;
using DialogGroup = wxStaticBox;
using DialogGroupSizer = wxStaticBoxSizer;
using DialogText = wxTextCtrl;
#endif
} // namespace navpilot_theme
#endif
