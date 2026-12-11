// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 310): uscita dei parametri su file o pipe, vedi NbmConsoleOut.hpp
#include "NbmConsoleOut.hpp"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace nbm
{
  namespace console
  {
    Target targetOf (void * handle)
    {
#ifdef Q_OS_WIN
      if (!handle || handle == INVALID_HANDLE_VALUE) return Target::None;
      switch (GetFileType (static_cast<HANDLE> (handle)))
        {
        case FILE_TYPE_DISK: return Target::File;
        case FILE_TYPE_PIPE: return Target::Pipe;
        case FILE_TYPE_CHAR:
          {
            // console vera (GetConsoleMode riesce): resta la finestra; altrimenti un dispositivo come NUL
            // («nbmodes.exe --version >nul && echo ok» in uno script): niente da scrivere e niente finestra
            DWORD mode = 0;
            return GetConsoleMode (static_cast<HANDLE> (handle), &mode) ? Target::None : Target::Null;
          }
        default: return Target::None;
        }
#else
      Q_UNUSED (handle);
      return Target::None;
#endif
    }

    QByteArray encode (QString const& text, Target target)
    {
      QString t = text;
      t.replace (QStringLiteral ("\r\n"), QStringLiteral ("\n"));
      if (!t.endsWith (QLatin1Char {'\n'})) t += QLatin1Char {'\n'};
      t.replace (QStringLiteral ("\n"), QStringLiteral ("\r\n"));
#ifdef Q_OS_WIN
      if (target == Target::Pipe)
        {
          auto const wide = reinterpret_cast<wchar_t const *> (t.utf16 ());
          int const n = WideCharToMultiByte (CP_OEMCP, 0, wide, t.size (), nullptr, 0, nullptr, nullptr);
          if (n > 0)
            {
              QByteArray out (n, Qt::Uninitialized);
              if (WideCharToMultiByte (CP_OEMCP, 0, wide, t.size (), out.data (), n, nullptr, nullptr) == n) return out;
            }
        }
#else
      Q_UNUSED (target);
#endif
      return t.toUtf8 ();
    }

    bool writeTo (void * handle, QString const& text)
    {
#ifdef Q_OS_WIN
      auto const target = targetOf (handle);
      if (target == Target::None) return false;
      if (target == Target::Null) return true;
      auto bytes = encode (text, target);
      // file nuovo con accenti (--view-cfg tradotto): BOM UTF-8, cosi' «type» di cmd e Get-Content di PowerShell 5
      // lo leggono giusto. Mai sul testo solo ASCII (--version resta «NBMODES-IC8TEM x.y.z» per findstr /b) ne' in
      // coda a un file che ha gia' qualcosa (>>)
      if (target == Target::File)
        {
          bool ascii = true;
          for (auto const ch : bytes) if (static_cast<unsigned char> (ch) > 0x7f) {ascii = false; break;}
          LARGE_INTEGER zero, pos;
          zero.QuadPart = 0;
          if (!ascii && SetFilePointerEx (static_cast<HANDLE> (handle), zero, &pos, FILE_CURRENT) && pos.QuadPart == 0)
            bytes.prepend (QByteArray::fromHex ("efbbbf"));
        }
      // WriteFile su una pipe puo' scrivere a pezzi: si continua finche' tutto e' passato
      qint64 done = 0;
      while (done < bytes.size ())
        {
          DWORD written = 0;
          DWORD const chunk = DWORD (qMin<qint64> (bytes.size () - done, 64 * 1024));
          // lettore della pipe chiuso (ERROR_NO_DATA, ERROR_BROKEN_PIPE) o pipe piena senza attesa: ci si ferma, ma
          // l'uscita era rediretta, quindi niente finestra
          if (!WriteFile (static_cast<HANDLE> (handle), bytes.constData () + done, chunk, &written, nullptr) || !written)
            return true;
          done += written;
        }
      // niente FlushFileBuffers: su una pipe aspetterebbe che il lettore abbia letto tutto (anche per sempre);
      // all'uscita del processo Windows chiude la maniglia e il testo resta
      return true;
#else
      Q_UNUSED (handle);
      Q_UNUSED (text);
      return false;
#endif
    }

    bool writeIfRedirected (QString const& text, bool errorStream)
    {
#ifdef Q_OS_WIN
      return writeTo (GetStdHandle (errorStream ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE), text);
#else
      Q_UNUSED (text);
      Q_UNUSED (errorStream);
      return false;
#endif
    }
  }
}
