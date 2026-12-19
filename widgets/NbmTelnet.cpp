// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmTelnet.hpp"

#include <QRegularExpression>

namespace nbm
{
  namespace telnet
  {
    QString clean (QString text)
    {
      QString out;
      out.reserve (text.size ());
      for (int i = 0; i < text.size (); ++i)
        {
          ushort const c = text.at (i).unicode ();
          if (c == 0xFF)   // IAC: «IAC IAC» = carattere 255, «IAC WILL/WONT/DO/DONT x» = 3 byte, «IAC SB ... IAC SE»
            {
              if (i + 1 >= text.size ()) break;
              ushort const cmd = text.at (i + 1).unicode ();
              if (cmd == 0xFF) {++i; continue;}
              if (cmd >= 0xFB && cmd <= 0xFE) {i += 2; continue;}
              if (cmd == 0xFA)
                {
                  int const end = text.indexOf (QString {QChar {0xFF}} + QChar {0xF0}, i + 2);
                  i = end < 0 ? text.size () : end + 1;
                  continue;
                }
              ++i;   // altri comandi di 2 byte (NOP, GA...)
              continue;
            }
          if (c == 0x1B)   // ESC: colori ANSI «ESC [ ... lettera», altrimenti solo l'ESC
            {
              if (i + 1 < text.size () && text.at (i + 1) == QLatin1Char {'['})
                {
                  int j = i + 2;
                  while (j < text.size () && !(text.at (j).unicode () >= 0x40 && text.at (j).unicode () <= 0x7E)) ++j;
                  i = j;
                }
              continue;
            }
          if (c == '\t' || c == '\n') {out += QChar {c}; continue;}
          if (c < 0x20 || c == 0x7F || (c >= 0x80 && c < 0xA0)) continue;
          out += QChar {c};
        }
      return out;
    }

    bool carriesPassword (QString const& command)
    {
      static QRegularExpression const re {R"(^\s*(?:set/pass\w*|pass\w*)(?:\s|$))", QRegularExpression::CaseInsensitiveOption};
      return re.match (command).hasMatch ();
    }

    bool asksPassword (QString const& text)
    {
      // «password:», «Enter old password:», «Re-enter password again:», «Password (again):», «passwd?»
      static QRegularExpression const re {R"(pass(?:word|wd)\b[^\n]{0,24}[:?]\s*$)", QRegularExpression::CaseInsensitiveOption};
      return re.match (text.trimmed ()).hasMatch () || re.match (text).hasMatch ();
    }

    QString shown (QString const& command, bool secretNext, QString const& hidden)
    {
      if (secretNext) return hidden;
      if (!carriesPassword (command)) return command;
      auto const first = command.trimmed ().section (QRegularExpression {R"(\s+)"}, 0, 0);
      return command.trimmed () == first ? first : first + ' ' + hidden;
    }

    bool looksLikePrompt (QString const& fragment)
    {
      auto const t = fragment.trimmed ();
      if (t.isEmpty () || t.size () > 120) return false;
      auto const last = t.at (t.size () - 1);
      return last == ':' || last == '?' || last == '>' || last == '#';
    }

    void History::add (QString const& command)
    {
      auto const c = command.trimmed ();
      pos_ = -1;
      draft_.clear ();
      if (c.isEmpty () || carriesPassword (c)) return;
      if (!items_.isEmpty () && items_.last () == c) return;
      items_ << c;
      while (items_.size () > max_) items_.removeFirst ();
    }

    QString History::older (QString const& current)
    {
      if (items_.isEmpty ()) return current;
      if (pos_ < 0) {draft_ = current; pos_ = items_.size ();}
      if (pos_ > 0) --pos_;
      return items_.at (pos_);
    }

    QString History::newer (QString const& current)
    {
      if (pos_ < 0) return current;
      if (++pos_ >= items_.size ())
        {
          pos_ = -1;
          return draft_;
        }
      return items_.at (pos_);
    }
  }
}
