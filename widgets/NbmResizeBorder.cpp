// NBMODES-IC8TEM - bordi delle finestre piu' facili da prendere (GPLv3)
#include "NbmResizeBorder.hpp"

#include <QCoreApplication>

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <windows.h>
#include <windowsx.h>

namespace
{
  class ResizeFilter final : public QAbstractNativeEventFilter
  {
  public:
    bool nativeEventFilter (QByteArray const& type, void * message, long * result) override
    {
      if (type != "windows_generic_MSG" || !message || !result) return false;
      auto const * msg = static_cast<MSG const *> (message);
      if (msg->message != WM_NCHITTEST) return false;
      LONG const style = GetWindowLong (msg->hwnd, GWL_STYLE);
      if (!(style & WS_THICKFRAME) || (style & WS_CHILD) || IsZoomed (msg->hwnd)) return false;
      RECT c;
      if (!GetClientRect (msg->hwnd, &c)) return false;
      POINT tl {c.left, c.top}, br {c.right, c.bottom};
      ClientToScreen (msg->hwnd, &tl);
      ClientToScreen (msg->hwnd, &br);
      POINT const p {GET_X_LPARAM (msg->lParam), GET_Y_LPARAM (msg->lParam)};
      if (p.x < tl.x || p.x >= br.x || p.y < tl.y || p.y >= br.y) return false;   // fuori dall'area interna
      int const b = 6;
      bool const left = p.x < tl.x + b, right = p.x >= br.x - b, bottom = p.y >= br.y - b;
      if (bottom && left) *result = HTBOTTOMLEFT;
      else if (bottom && right) *result = HTBOTTOMRIGHT;
      else if (bottom) *result = HTBOTTOM;
      else if (left) *result = HTLEFT;
      else if (right) *result = HTRIGHT;
      else return false;
      return true;
    }
  };
}

namespace nbm
{
  void installResizeBorder ()
  {
    static ResizeFilter filter;
    if (auto * app = QCoreApplication::instance ()) app->installNativeEventFilter (&filter);
  }
}
#else
namespace nbm
{
  void installResizeBorder () {}
}
#endif
