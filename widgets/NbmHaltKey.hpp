// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (22/12, voce 578): Alt+H ferma sempre la trasmissione, in ogni lingua e in ogni vista.
// La finestra principale lo gestiva solo in fondo (keyPressEvent), quando nessun altro prendeva il tasto. Ma le
// lettere Alt+ dei menu e dei pulsanti seguono la traduzione: in inglese, tedesco, spagnolo, giapponese... Alt+H apriva
// un menu («&Help», «&Hilfe», «&Herramientas»), e con il cursore in un campo di testo scriveva una «h» nel nominativo.
// Qui il tasto si prende per primo: nessuna scorciatoia, nessun campo, si ferma la TX.
#ifndef NBM_HALT_KEY_HPP
#define NBM_HALT_KEY_HPP

#include <functional>
#include <utility>

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QObject>

namespace nbm
{
  class HaltKey final
    : public QObject
  {
  public:
    explicit HaltKey (std::function<void ()> halt, QObject * parent = nullptr)
      : QObject {parent}
      , halt_ {std::move (halt)}
    {
      qApp->installEventFilter (this);
    }

    // AltGr arriva come Ctrl+Alt e serve a scrivere: non e' Alt+H
    static bool matches (QKeyEvent const& event)
    {
      return isH (event) && (event.modifiers () & Qt::AltModifier)
        && !(event.modifiers () & (Qt::ControlModifier | Qt::MetaModifier));
    }

  protected:
    // Prima il tipo dell'evento: il filtro vede tutti gli eventi del programma e sui PC vecchi deve costare niente
    bool eventFilter (QObject *, QEvent * event) override
    {
      auto const type = event->type ();
      if (type != QEvent::ShortcutOverride && type != QEvent::KeyPress) return false;
      auto const& key = *static_cast<QKeyEvent *> (event);
      if (!matches (key)) return false;
      // Una finestra che blocca il programma cerca prima fra le sue lettere (in Impostazioni «&Hardware»). Se nessuno usa
      // la H, il tasto torna qui come KeyPress e ferma la TX: un avviso con solo OK puo' comparire mentre si trasmette
      if (type == QEvent::ShortcutOverride && QApplication::activeModalWidget ()) return false;
      event->accept ();   // ShortcutOverride accettato: Qt non cerca scorciatoie e il tasto arriva come KeyPress
      if (type == QEvent::KeyPress && !key.isAutoRepeat ()) halt_ ();
      return true;
    }

  private:
    // Con una tastiera russa, greca o araba il tasto H arriva a Qt come «Р», «Η»...: il codice di Windows resta quello di H.
    // Con una lettera latina vale la lettera: nella tastiera azera quel codice e' della «N»
    static bool isH (QKeyEvent const& event)
    {
#if defined (Q_OS_WIN)
      bool const latin = event.key () >= Qt::Key_A && event.key () <= Qt::Key_Z;
      if (!latin && event.nativeVirtualKey () == 0x48) return true;
#endif
      return event.key () == Qt::Key_H;
    }

    std::function<void ()> halt_;
  };
}

#endif
