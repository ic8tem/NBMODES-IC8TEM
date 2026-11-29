// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmKeychain.hpp"

#include <QProcess>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincred.h>
#endif

namespace nbm
{
  namespace keychain
  {
    namespace
    {
#ifdef Q_OS_WIN
      std::wstring target (QString const& service, QString const& account)
      {
        return (service + '/' + account).toStdWString ();
      }
#else
      bool run (QString const& program, QStringList const& args, QByteArray const& input, QByteArray * out = nullptr)
      {
        if (QStandardPaths::findExecutable (program).isEmpty ()) return false;
        QProcess p;
        p.start (program, args);
        if (!p.waitForStarted (3000)) return false;
        if (!input.isEmpty ()) p.write (input);
        p.closeWriteChannel ();
        if (!p.waitForFinished (10000)) {p.kill (); return false;}
        if (out) *out = p.readAllStandardOutput ();
        return p.exitStatus () == QProcess::NormalExit && p.exitCode () == 0;
      }
#endif
    }

    bool available ()
    {
#if defined (Q_OS_WIN)
      return true;
#elif defined (Q_OS_MACOS)
      return !QStandardPaths::findExecutable ("security").isEmpty ();
#else
      return !QStandardPaths::findExecutable ("secret-tool").isEmpty ();
#endif
    }

    bool store (QString const& service, QString const& account, QString const& secret)
    {
#if defined (Q_OS_WIN)
      auto const t = target (service, account);
      auto const user = account.toStdWString ();
      auto const blob = secret.toUtf8 ();
      CREDENTIALW c {};
      c.Type = CRED_TYPE_GENERIC;
      c.TargetName = const_cast<LPWSTR> (t.c_str ());
      c.UserName = const_cast<LPWSTR> (user.c_str ());
      c.CredentialBlobSize = DWORD (blob.size ());
      c.CredentialBlob = reinterpret_cast<LPBYTE> (const_cast<char *> (blob.constData ()));
      c.Persist = CRED_PERSIST_LOCAL_MACHINE;
      return CredWriteW (&c, 0);
#elif defined (Q_OS_MACOS)
      // -U aggiorna se esiste; il segreto passa come argomento (non resta su disco)
      return run ("security", {"add-generic-password", "-U", "-s", service, "-a", account, "-w", secret}, {});
#else
      return run ("secret-tool", {"store", "--label", service + " " + account, "service", service, "account", account},
                  secret.toUtf8 ());
#endif
    }

    QString load (QString const& service, QString const& account)
    {
#if defined (Q_OS_WIN)
      auto const t = target (service, account);
      PCREDENTIALW c {nullptr};
      if (!CredReadW (t.c_str (), CRED_TYPE_GENERIC, 0, &c)) return {};
      auto const s = QString::fromUtf8 (reinterpret_cast<char const *> (c->CredentialBlob), int (c->CredentialBlobSize));
      CredFree (c);
      return s;
#elif defined (Q_OS_MACOS)
      QByteArray out;
      if (!run ("security", {"find-generic-password", "-s", service, "-a", account, "-w"}, {}, &out)) return {};
      return QString::fromUtf8 (out).trimmed ();
#else
      QByteArray out;
      if (!run ("secret-tool", {"lookup", "service", service, "account", account}, {}, &out)) return {};
      return QString::fromUtf8 (out);
#endif
    }

    bool remove (QString const& service, QString const& account)
    {
#if defined (Q_OS_WIN)
      auto const t = target (service, account);
      return CredDeleteW (t.c_str (), CRED_TYPE_GENERIC, 0);
#elif defined (Q_OS_MACOS)
      return run ("security", {"delete-generic-password", "-s", service, "-a", account}, {});
#else
      return run ("secret-tool", {"clear", "service", service, "account", account}, {});
#endif
    }
  }
}
