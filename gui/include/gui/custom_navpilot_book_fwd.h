#ifndef CUSTOM_NAVPILOT_BOOK_FWD_H
#define CUSTOM_NAVPILOT_BOOK_FWD_H
#include <wx/notebook.h>
namespace navpilot_theme {
#ifdef __WXMSW__
class DialogBook;
#else
using DialogBook = wxNotebook;
#endif
}
#endif
