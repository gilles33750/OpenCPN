// Custom OpenCPN V2.1 chart menu. Included after canvas command identifiers.
// Windows-only: other platforms retain the standard wxMenu.
#ifndef CUSTOM_CANVAS_MENU_H
#define CUSTOM_CANVAS_MENU_H

namespace custom_canvas_menu {

struct Entry {
  wxString label;
  wxMenuItem* item = nullptr;
  std::vector<Entry> children;

  bool Enabled() const {
    return item ? item->IsEnabled() &&
                      (!item->GetSubMenu() || !children.empty()) :
                  !children.empty();
  }
};
using Entries = std::vector<Entry>;
static bool menuActive = false;
struct ActiveMenuGuard {
  ActiveMenuGuard() { menuActive = true; }
  ~ActiveMenuGuard() { menuActive = false; }
};

enum Group {
  Navigation, Weather, Routes, Routing, Ais, Anchorage, Tides, Charts,
  Tools, Extensions, GroupCount
};

inline wxString GroupName(Group group) {
  switch (group) {
    case Navigation: return wxS("Navigation");
    case Weather: return wxS("M\u00e9t\u00e9o");
    case Routes: return wxS("Routes et points");
    case Routing: return wxS("Routage");
    case Ais: return wxS("AIS");
    case Anchorage: return wxS("Mouillage");
    case Tides: return wxS("Mar\u00e9es et courants");
    case Charts: return wxS("Cartographie");
    case Tools: return wxS("Outils");
    default: return wxS("Extensions");
  }
}

inline wxString ActionLabel(const wxString& input) {
  wxString out = input;
  out.Trim(true).Trim(false);
  if (!out.empty()) out = out.Left(1).Upper() + out.Mid(1);
  return out;
}

// Match only the actual registered NavPilot/Bandeau command labels.
// Do not infer the on/off state or manufacture a new plugin callback.
inline Group PluginGroup(Entry& entry) {
  wxString lower = entry.label.Lower();
  wxString tail = lower.AfterFirst(':');
  tail.Trim(true).Trim(false);
  if (lower.StartsWith("navigation :")) {
    if (tail == "afficher/masquer")
      entry.label = wxS("Afficher / masquer");
    else if (tail == "disposition")
      entry.label = wxS("Configurer la disposition");
    else
      entry.label = ActionLabel(entry.label.AfterFirst(':'));
    return Navigation;
  }
  if (lower.StartsWith("meteo :") ||
      lower.StartsWith(wxS("m\u00e9t\u00e9o :"))) {
    if (tail == "afficher/masquer")
      entry.label = wxS("Afficher / masquer");
    else if (tail == "disposition")
      entry.label = wxS("Configurer la disposition");
    else if (tail == "choisir les instruments")
      entry.label = wxS("Configurer les instruments");
    else
      entry.label = ActionLabel(entry.label.AfterFirst(':'));
    return Weather;
  }
  if (lower.StartsWith("route :")) {
    entry.label = ActionLabel(entry.label.AfterFirst(':'));
    return Routes;
  }
  if (lower.StartsWith(wxS("encart m\u00e9t\u00e9o :"))) return Weather;
  if (lower.StartsWith(wxS("pr\u00e9vision grib :"))) return Weather;
  if (lower.StartsWith("encart ais :")) return Ais;
  if (lower.StartsWith("navpilot :") || lower.StartsWith("bandeau :")) {
    if (tail.StartsWith(wxS("choisir les donn\u00e9es"))) {
      entry.label = wxS("Configurer les instruments");
      return Navigation;
    }
    if (tail.Contains("ais")) {
      entry.label = ActionLabel(entry.label.AfterFirst(':'));
      return Ais;
    }
    if (tail.Contains("routage") || tail.Contains(wxS("trac\u00e9s calcul\u00e9s")) ||
        tail.Contains(wxS("l\u00e9gende m\u00e9t\u00e9o")) ||
        tail.Contains(wxS("suivi du vent r\u00e9el")) ||
        tail.Contains("barbules sur toute la carte")) {
      entry.label = ActionLabel(entry.label.AfterFirst(':'));
      return Routing;
    }
    if (tail.Contains("barbules") || tail.Contains("isobares")) {
      entry.label = ActionLabel(entry.label.AfterFirst(':'));
      return Weather;
    }
  }
  return Extensions;
}

inline Group CommandGroup(Entry& entry) {
  if (!entry.item) return Extensions;
  switch (entry.item->GetId()) {
    case ID_DEF_MENU_GOTO_HERE:
    case ID_DEF_MENU_MOVE_BOAT_HERE:
    case ID_DEF_ZERO_XTE: return Navigation;
    case ID_DEF_MENU_DROP_WP:
    case ID_DEF_MENU_NEW_RT:
    case ID_PASTE_WAYPOINT:
    case ID_PASTE_ROUTE:
    case ID_PASTE_TRACK: return Routes;
    case ID_DEF_MENU_AISTARGETLIST:
    case ID_DEF_MENU_AIS_CPAWARNING: return Ais;
    case ID_WP_MENU_SET_ANCHORWATCH:
    case ID_WP_MENU_CLEAR_ANCHORWATCH: return Anchorage;
    case ID_DEF_MENU_TIDEINFO:
    case ID_DEF_MENU_CURRENTINFO: return Tides;
    case ID_DEF_MENU_MAX_DETAIL:
    case ID_DEF_MENU_SCALE_IN:
    case ID_DEF_MENU_SCALE_OUT:
    case ID_DEF_MENU_QUERY:
    case ID_DEF_MENU_GOTOPOSITION:
    case ID_DEF_MENU_CM93OFFSET_DIALOG:
    case ID_DEF_MENU_QUILTREMOVE:
    case ID_DEF_MENU_COGUP:
    case ID_DEF_MENU_NORTHUP:
    case ID_DEF_MENU_HEADUP:
    case ID_DEF_MENU_TOGGLE_FULL: return Charts;
    case ID_UNDO:
    case ID_REDO:
    case ID_DEF_MENU_ACTIVATE_MEASURE:
    case ID_DEF_MENU_DEACTIVATE_MEASURE:
    case ID_DGB_MENU_NMEA_WINDOW: return Tools;
    default: break;
  }
  if (entry.item->GetSubMenu()) {
    if (entry.label == _("Chart Groups")) return Charts;
    if (entry.label == _("Debug")) return Tools;
  }
  return PluginGroup(entry);
}

inline Entries ReadMenu(wxMenu* menu, wxMenu* mainMenu) {
  Entries direct;
  Entries groups[GroupCount];
  for (auto* item : menu->GetMenuItems()) {
    if (item->IsSeparator()) continue;
    Entry entry;
    entry.item = item;
    entry.label = item->GetItemLabelText();
    if (item->GetSubMenu())
      entry.children = ReadMenu(item->GetSubMenu(), mainMenu);
    if (menu == mainMenu &&
        item->GetId() != ID_RC_MENU_FINISH &&
        item->GetId() != ID_DEF_MENU_DEACTIVATE_MEASURE) {
      auto group = CommandGroup(entry);
      groups[group].push_back(std::move(entry));
    } else {
      direct.push_back(std::move(entry));
    }
  }
  if (menu == mainMenu) {
    for (int i = 0; i < GroupCount; ++i) {
      if (groups[i].empty()) continue;
      Entry category;
      category.label = GroupName(static_cast<Group>(i));
      category.children = std::move(groups[i]);
      direct.push_back(std::move(category));
    }
  }
  return direct;
}

// One synchronous transient window for the whole interaction. Keeping the
// existing menus alive until Run() returns preserves CanvasMenuHandler's
// original lifetime, command IDs, chart coordinates and plugin dispatch.
class Popup final : public wxPopupTransientWindow {
public:
  bool Init(wxWindow* parent, wxMenu* menu, wxMenu* mainMenu,
            wxPoint anchor, const wxFont& font, bool dim) {
    m_root = ReadMenu(menu, mainMenu);
    if (m_root.empty()) return false;
    // Keep the selected route/waypoint/AIS name visible, as in the native menu.
    if (menu != mainMenu && !menu->GetTitle().empty()) {
      Entry title;
      title.label = menu->GetTitle();
      m_root.insert(m_root.begin(), std::move(title));
    }
    int display = wxDisplay::GetFromPoint(anchor);
    m_work = wxDisplay(display == wxNOT_FOUND ? 0 : display).GetClientArea();
    if (m_work.width < parent->FromDIP(280) ||
        m_work.height < parent->FromDIP(170)) return false;
    if (!Create(parent, wxBORDER_NONE | wxPU_CONTAINS_CONTROLS)) return false;

    m_bg = dim ? wxColour(21, 27, 43) : wxColour(30, 43, 68);
    m_hover = dim ? wxColour(39, 51, 72) : wxColour(49, 72, 105);
    m_fg = dim ? wxColour(180, 191, 210) : wxColour(247, 249, 253);
    m_muted = dim ? wxColour(99, 110, 128) : wxColour(153, 167, 187);
    m_font = font;
    m_font.SetWeight(wxFONTWEIGHT_BOLD);
    m_font.SetPointSize(wxMax(11, m_font.GetPointSize()));
    m_pad = parent->FromDIP(6);
    m_gap = parent->FromDIP(4);
    m_radius = parent->FromDIP(9);
    m_inset = parent->FromDIP(12);
    m_surface = new wxWindow(this, wxID_ANY);
    m_surface->SetBackgroundStyle(wxBG_STYLE_PAINT);
    m_surface->SetFont(m_font);
    wxClientDC dc(m_surface);
    dc.SetFont(m_font);
    m_row = wxMax(parent->FromDIP(34), dc.GetCharHeight() + 2 * m_pad);
    m_maxRows = (m_work.height - 2 * m_pad) / m_row;
    if (m_maxRows < 3) return false;
    m_rootW = Width(dc, m_root, parent->FromDIP(190), parent->FromDIP(340));
    m_childW = parent->FromDIP(240);
    ChildWidth(dc, m_root, m_childW, parent->FromDIP(400));
    m_rootW = wxMin(m_rootW, m_work.width);
    m_childW = wxMin(m_childW, m_work.width);
    m_single = m_rootW + m_gap + m_childW > m_work.width;
    if (m_single) m_rootW = m_childW = wxMax(m_rootW, m_childW);
    int left = m_work.x, right = m_work.x + m_work.width;
    m_rootPos.x = Clamp(anchor.x, left, right - m_rootW);
    if (!m_single) {
      int availableRight = right - m_rootPos.x - m_rootW;
      int availableLeft = m_rootPos.x - left;
      m_openLeft = availableRight < m_childW + m_gap &&
                   availableLeft > availableRight;
      if (m_openLeft)
        m_rootPos.x = wxMax(m_rootPos.x, left + m_childW + m_gap);
      else
        m_rootPos.x = wxMin(m_rootPos.x, right - m_rootW - m_gap - m_childW);
    }
    m_rootPos.y = Clamp(anchor.y, m_work.y,
                       m_work.y + m_work.height - Height(m_root, false));

    m_surface->Bind(wxEVT_PAINT, &Popup::Paint, this);
    m_surface->Bind(wxEVT_MOTION, &Popup::Motion, this);
    m_surface->Bind(wxEVT_LEAVE_WINDOW, &Popup::Leave, this);
    m_surface->Bind(wxEVT_LEFT_DOWN, &Popup::Press, this);
    m_surface->Bind(wxEVT_LEFT_UP, &Popup::Click, this);
    m_surface->Bind(wxEVT_MOUSEWHEEL, &Popup::Wheel, this);
    Bind(wxEVT_CHAR_HOOK, &Popup::Key, this);
    LayoutPopup();
    return true;
  }

  wxMenuItem* Run() {
    ActiveMenuGuard guard;
    wxGUIEventLoop loop;
    m_loop = &loop;
    wxPopupTransientWindow::Popup(m_surface);
    if (!IsShown()) m_done = true;
    if (!m_done) {
      m_loopStarted = true;
      loop.Run();
      m_loopStarted = false;
    }
    m_loop = nullptr;
    Dismiss();
    return m_result;
  }

protected:
  void OnDismiss() override { Finish(); }

private:
  struct State { int first = 0; int selected = -1; };
  struct Pane {
    const Entries* entries = nullptr;
    wxRect rect;
    State* state = nullptr;
    bool back = false;
    bool scroll = false;
    int shown = 0;
  };
  enum Hit { None = -1, Up = -2, Down = -3 };

  static int Clamp(int value, int lo, int hi) {
    return wxMax(lo, wxMin(value, hi));
  }
  int Width(wxDC& dc, const Entries& entries, int minWidth, int maxWidth) {
    int width = minWidth;
    for (const auto& entry : entries) {
      wxCoord w, h;
      dc.GetTextExtent(entry.label, &w, &h);
      width = wxMax(width, int(w) + 4 * m_inset);
    }
    return wxMin(width, maxWidth);
  }
  void ChildWidth(wxDC& dc, const Entries& entries, int& w, int cap) {
    for (const auto& entry : entries) {
      if (entry.children.empty()) continue;
      w = wxMax(w, Width(dc, entry.children, w, cap));
      ChildWidth(dc, entry.children, w, cap);
    }
  }
  int Height(const Entries& entries, bool back) const {
    int n = int(entries.size()) + int(back);
    return 2 * m_pad + m_row * wxMin(n, m_maxRows);
  }
  int Total(const Pane& pane) const {
    return int(pane.entries->size()) + int(pane.back);
  }
  const Entry* At(const Pane& pane, int logical) const {
    int i = logical - int(pane.back);
    if (i < 0 || i >= int(pane.entries->size())) return nullptr;
    return &(*pane.entries)[i];
  }
  bool IsBack(const Pane& pane, int logical) const {
    return pane.back && logical == 0;
  }
  void Setup(Pane& pane, const Entries& entries, State& state, bool back,
             wxRect rect) {
    pane.entries = &entries;
    pane.state = &state;
    pane.rect = rect;
    pane.back = back;
    pane.scroll = Total(pane) > m_maxRows;
    pane.shown = pane.scroll ? m_maxRows - 2 : Total(pane);
    state.first = Clamp(state.first, 0, Total(pane) - pane.shown);
  }
  void LayoutPopup() {
    m_panes.clear();
    wxRect rootRect(m_rootPos, wxSize(m_rootW, Height(m_root, false)));
    const bool child = !m_pages.empty();
    wxRect childRect;
    if (child) {
      bool back = m_single || m_pages.size() > 1;
      int h = Height(*m_pages.back(), back);
      int y = Clamp(m_rootPos.y, m_work.y, m_work.y + m_work.height - h);
      int x = m_single ? m_rootPos.x :
          (m_openLeft ? m_rootPos.x - m_gap - m_childW :
                        m_rootPos.x + m_rootW + m_gap);
      childRect = wxRect(x, y, m_childW, h);
    }
    wxRect bounds = (child && m_single) ? childRect : rootRect;
    if (child && !m_single) bounds.Union(childRect);
    if (!(child && m_single)) {
      Pane p;
      wxRect r = rootRect;
      r.Offset(-bounds.x, -bounds.y);
      Setup(p, m_root, m_rootState, false, r);
      m_panes.push_back(p);
    }
    if (child) {
      Pane p;
      wxRect r = childRect;
      r.Offset(-bounds.x, -bounds.y);
      Setup(p, *m_pages.back(), m_childState, m_single || m_pages.size() > 1, r);
      m_panes.push_back(p);
    }

    SetSize(bounds);
    m_surface->SetSize(wxRect(wxPoint(0, 0), GetClientSize()));
    // Native region makes the outer corners and the gap genuinely transparent.
    // On SetWindowRgn success, Windows owns the HRGN.
    HRGN region = ::CreateRectRgn(0, 0, 0, 0);
    if (region) {
      for (const auto& pane : m_panes) {
        const auto& r = pane.rect;
        HRGN rounded = ::CreateRoundRectRgn(
            r.x, r.y, r.x + r.width, r.y + r.height,
            2 * m_radius, 2 * m_radius);
        if (rounded) {
          ::CombineRgn(region, region, rounded, RGN_OR);
          ::DeleteObject(rounded);
        }
      }
      if (!::SetWindowRgn(reinterpret_cast<HWND>(GetHandle()), region, TRUE))
        ::DeleteObject(region);
    }
    m_surface->Refresh(false);
  }
  wxRect Row(const Pane& pane, int row) const {
    return wxRect(pane.rect.x + m_pad,
                  pane.rect.y + m_pad + row * m_row,
                  pane.rect.width - 2 * m_pad, m_row);
  }
  void Chevron(wxDC& dc, int x, int y, bool left) {
    int d = wxMax(3, m_inset / 3);
    int direction = left ? -1 : 1;
    dc.DrawLine(x - direction * d, y - d, x + direction * d, y);
    dc.DrawLine(x + direction * d, y, x - direction * d, y + d);
  }
  void ScrollArrow(wxDC& dc, const wxRect& r, bool down, bool enabled) {
    dc.SetPen(wxPen(enabled ? m_fg : m_muted, 2));
    int x = r.x + r.width / 2, y = r.y + r.height / 2;
    int d = wxMax(3, m_inset / 3), sign = down ? 1 : -1;
    dc.DrawLine(x - d, y - sign * d, x, y + sign * d);
    dc.DrawLine(x, y + sign * d, x + d, y - sign * d);
  }
  void Paint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(m_surface);
    dc.SetBackground(wxBrush(m_bg));
    dc.Clear();
    dc.SetFont(m_font);
    for (auto& pane : m_panes) {
      dc.SetPen(*wxTRANSPARENT_PEN);
      dc.SetBrush(wxBrush(m_bg));
      dc.DrawRoundedRectangle(pane.rect, m_radius);
      if (pane.scroll) {
        ScrollArrow(dc, Row(pane, 0), false, pane.state->first > 0);
        ScrollArrow(dc, Row(pane, m_maxRows - 1), true,
                    pane.state->first + pane.shown < Total(pane));
      }
      for (int i = 0; i < pane.shown; ++i) {
        int logical = pane.state->first + i;
        bool back = IsBack(pane, logical);
        const Entry* entry = At(pane, logical);
        if (!entry && !back) continue;
        bool enabled = back || entry->Enabled();
        bool sub = entry && !entry->children.empty();
        auto r = Row(pane, i + int(pane.scroll));
        if (enabled && (pane.state->selected == logical ||
                        (pane.entries == &m_root && !m_pages.empty() &&
                         logical == m_openRoot))) {
          dc.SetPen(*wxTRANSPARENT_PEN);
          dc.SetBrush(wxBrush(m_hover));
          dc.DrawRoundedRectangle(r, m_radius / 2);
        }
        wxString label = back ? wxS("Retour") : entry->label;
        int x = r.x + m_inset;
        bool checked = entry && entry->item && entry->item->IsCheckable() &&
                       entry->item->IsChecked();
        if (checked) label = wxS("\u2713  ") + label;
        int textWidth = r.width - 3 * m_inset;
        label = wxControl::Ellipsize(label, dc, wxELLIPSIZE_END, textWidth);
        dc.SetTextForeground(enabled ? m_fg : m_muted);
        dc.DrawText(label, x, r.y + (r.height - dc.GetCharHeight()) / 2);
        if (back || sub) {
          dc.SetPen(wxPen(enabled ? m_fg : m_muted, 2));
          Chevron(dc, r.x + r.width - m_inset, r.y + r.height / 2,
                  back || (pane.entries == &m_root && m_openLeft && !m_single));
        }
      }
    }
  }
  int HitTest(const Pane& pane, wxPoint point) const {
    if (!pane.rect.Contains(point)) return None;
    int y = point.y - pane.rect.y - m_pad;
    if (y < 0) return None;
    int row = y / m_row;
    if (pane.scroll && row == 0) return Up;
    if (pane.scroll && row == m_maxRows - 1) return Down;
    int i = row - int(pane.scroll);
    if (i < 0 || i >= pane.shown) return None;
    return pane.state->first + i;
  }
  int PaneAt(wxPoint point) const {
    for (int i = 0; i < int(m_panes.size()); ++i)
      if (m_panes[i].rect.Contains(point)) return i;
    return -1;
  }
  void Motion(wxMouseEvent& event) {
    int p = PaneAt(event.GetPosition());
    if (p < 0) return;
    auto& pane = m_panes[p];
    int hit = HitTest(pane, event.GetPosition());
    if (hit >= 0) {
      pane.state->selected = hit;
      m_focusChild = pane.entries != &m_root;
      m_surface->Refresh(false);
    }
  }
  void Leave(wxMouseEvent&) {
    // Keep the open category highlighted while moving into its submenu.
    m_surface->Refresh(false);
  }
  void Scroll(Pane& pane, int delta) {
    pane.state->first = Clamp(pane.state->first + delta, 0,
                              Total(pane) - pane.shown);
    m_surface->Refresh(false);
  }
  void Wheel(wxMouseEvent& event) {
    int p = PaneAt(event.GetPosition());
    if (p >= 0 && event.GetWheelRotation() != 0)
      Scroll(m_panes[p], event.GetWheelRotation() > 0 ? -3 : 3);
  }
  void Press(wxMouseEvent& event) {
    m_pressedPane = PaneAt(event.GetPosition());
    m_pressedRow = m_pressedPane < 0 ? None :
        HitTest(m_panes[m_pressedPane], event.GetPosition());
  }
  void Click(wxMouseEvent& event) {
    int pressedPane = m_pressedPane, pressedRow = m_pressedRow;
    m_pressedPane = -1;
    m_pressedRow = None;
    int p = PaneAt(event.GetPosition());
    if (p < 0 || p != pressedPane) return;
    int hit = HitTest(m_panes[p], event.GetPosition());
    if (pressedRow != hit) return;
    if (hit == Up || hit == Down) {
      Scroll(m_panes[p], hit == Up ? -1 : 1);
      return;
    }
    if (hit >= 0) Activate(m_panes[p], hit);
  }
  void Activate(Pane& pane, int logical) {
    if (IsBack(pane, logical)) { Back(); return; }
    const Entry* entry = At(pane, logical);
    if (!entry || !entry->Enabled()) return;
    if (!entry->children.empty()) {
      if (pane.entries == &m_root) {
        m_rootState.selected = logical;
        m_openRoot = logical;
        m_pages.clear();
      }
      m_pages.push_back(&entry->children);
      m_childState = State();
      m_childState.selected = 0;
      m_focusChild = true;
      LayoutPopup();
    } else if (entry->item && !entry->item->GetSubMenu()) {
      m_result = entry->item;
      Finish();
    }
  }
  void Back() {
    if (m_pages.empty()) { Finish(); return; }
    m_pages.pop_back();
    m_childState = State();
    m_childState.selected = 0;
    m_focusChild = !m_pages.empty();
    LayoutPopup();
  }
  void Key(wxKeyEvent& event) {
    if (m_panes.empty()) return;
    int code = event.GetKeyCode();
    if (code == WXK_ESCAPE) { Finish(); return; }
    Pane& pane = (m_focusChild && !m_pages.empty()) ?
        m_panes.back() : m_panes.front();
    int& selected = pane.state->selected;
    if (code == WXK_LEFT) {
      if (!m_pages.empty()) Back();
      return;
    }
    if (code == WXK_UP || code == WXK_DOWN || code == WXK_HOME || code == WXK_END) {
      if (code == WXK_HOME) selected = 0;
      else if (code == WXK_END) selected = Total(pane) - 1;
      else selected = Clamp(selected + (code == WXK_UP ? -1 : 1), 0,
                             Total(pane) - 1);
      if (selected < pane.state->first) pane.state->first = selected;
      if (selected >= pane.state->first + pane.shown)
        pane.state->first = selected - pane.shown + 1;
      m_surface->Refresh(false);
      return;
    }
    if (code == WXK_RIGHT || code == WXK_RETURN || code == WXK_NUMPAD_ENTER ||
        code == WXK_SPACE) {
      if (selected < 0) selected = 0;
      if (code == WXK_RIGHT) {
        const Entry* e = At(pane, selected);
        if (!e || e->children.empty()) return;
      }
      Activate(pane, selected);
      return;
    }
    // Never let an unhandled keystroke trigger an underlying chart shortcut.
  }
  void Finish() {
    if (m_done) return;
    m_done = true;
    Dismiss();
    if (m_loop && m_loopStarted) m_loop->ScheduleExit(0);
  }

  Entries m_root;
  std::vector<const Entries*> m_pages;
  std::vector<Pane> m_panes;
  State m_rootState, m_childState;
  wxRect m_work;
  wxPoint m_rootPos;
  wxWindow* m_surface = nullptr;
  wxFont m_font;
  wxColour m_bg, m_hover, m_fg, m_muted;
  int m_pad = 0, m_gap = 0, m_radius = 0, m_inset = 0, m_row = 0;
  int m_maxRows = 0, m_rootW = 0, m_childW = 0, m_openRoot = -1;
  int m_pressedPane = -1, m_pressedRow = None;
  bool m_single = false, m_openLeft = false, m_focusChild = false, m_done = false;
  bool m_loopStarted = false;
  wxGUIEventLoop* m_loop = nullptr;
  wxMenuItem* m_result = nullptr;
};

}  // namespace custom_canvas_menu

#endif
