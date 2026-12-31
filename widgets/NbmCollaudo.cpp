// IC8TEM-Claude (4/12): finestra «Collaudo» per la build di collaudo mirato Multi Answer + MAP.
#include "NbmCollaudo.hpp"

#include "Logger.hpp"
#include <boost/log/core.hpp>

#include <QApplication>
#include <QDateTime>
#include <QRegularExpression>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTextStream>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
  struct StepText {char const * title; char const * detail;};

  // i 16 passi della checklist Multi Answer + MAP (ordine consigliato: dal semplice al difficile)
  StepText const kSteps[] = {
    {"Multi Answer acceso / spento",
     "Accendi e spegni Multi Answer dal menu. L'indicatore cambia e nel registro compare la riga MULTI ANSWER."},
    {"Seriale: 2 chiamanti",
     "Con 1 slot chiama CQ. Se rispondono 2 stazioni, la seconda va in coda e viene lavorata dopo la prima."},
    {"Nessuna risposta dopo 4 tentativi",
     "Una stazione che smette di rispondere viene lasciata dopo 4 tentativi e si passa alla successiva in coda."},
    {"Coda vuota: torna in CQ (seriale)",
     "Finita la coda, il programma torna da solo a chiamare CQ."},
    {"Blocco su VHF e frequenze standard",
     "Su 50 MHz o piu', o entro 4 kHz da una frequenza della lista, senza «Sblocca gli slot TX» resta 1 slot."},
    {"Sblocco degli slot",
     "Con «Sblocca gli slot TX» acceso, sulla stessa frequenza diventano disponibili piu' slot."},
    {"2 slot senza SMSG",
     "MaxSlots 2, SMSG spento: due QSO in parallelo, ognuno con il suo messaggio."},
    {"3 slot con SMSG",
     "MaxSlots 3, SMSG acceso: i messaggi vengono condensati come in MSHV MAP."},
    {"RR73 non ferma il TX",
     "Con slot simultanei, dopo l'RR73 a una stazione il TX continua per le altre (correzione MAP-73)."},
    {"RR73 non ricevuto: niente doppio log",
     "Se l'altro non copia l'RR73 e ripete, il QSO viene registrato una sola volta (consigliato: log automatico acceso)."},
    {"Doppio clic su un CQ: in coda",
     "Doppio clic su una stazione che chiama CQ: va nella coda Multi Answer (come MSHV MAP)."},
    {"Clic su una stazione gia' in slot o in coda",
     "Non deve essere duplicata ne' rimessa in coda."},
    {"Coda vuota: torna in CQ (simultaneo)",
     "Con piu' slot, finiti tutti i QSO torna in CQ. Annota se succede senza una riga nel registro."},
    {"Insieme a Caccia W&P+",
     "Con la Caccia accesa annota cosa fa Multi Answer (si esclude o convivono)."},
    {"FT4 e FT8 Activity",
     "In FT4 e con FT8 Activity Multi Answer resta seriale (1 slot)."},
    {"Spunte del menu",
     "Le spunte del menu Multi Answer corrispondono a cio' che fa il programma e restano dopo il riavvio."},
  };
  int const kStepCount = int (sizeof kSteps / sizeof kSteps[0]);

  // ---- CRC-32 (polinomio zip 0xEDB88320)
  quint32 crc32 (QByteArray const& d)
  {
    static quint32 table[256];
    static bool ready = false;
    if (!ready)
      {
        for (quint32 i = 0; i < 256; ++i)
          {
            quint32 c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
          }
        ready = true;
      }
    quint32 c = 0xFFFFFFFFu;
    for (auto const ch : d) c = table[(c ^ static_cast<quint8> (ch)) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
  }

  void put16 (QByteArray& b, quint16 v) {b.append (char (v & 0xFF)); b.append (char (v >> 8));}
  void put32 (QByteArray& b, quint32 v) {put16 (b, quint16 (v & 0xFFFF)); put16 (b, quint16 (v >> 16));}

  // legge un file intero, o solo la coda se e' enorme (per non riempire la RAM dei PC vecchi)
  QByteArray readTail (QString const& path, qint64 maxBytes, bool * cut)
  {
    QFile f {path};
    *cut = false;
    if (!f.open (QIODevice::ReadOnly)) return {};
    if (f.size () > maxBytes)
      {
        *cut = true;
        f.seek (f.size () - maxBytes);
      }
    return f.readAll ();
  }
}

namespace nbm
{
  // ------------------------------------------------------------------ ZipWriter
  ZipWriter::ZipWriter (QString const& path)
    : file_ {new QFile {path}}
    , ok_ {false}
  {
    ok_ = file_->open (QIODevice::WriteOnly | QIODevice::Truncate);
  }

  ZipWriter::~ZipWriter ()
  {
    if (ok_) close ();
    delete file_;
  }

  bool ZipWriter::isOpen () const {return ok_;}

  bool ZipWriter::add (QString const& name, QByteArray const& data, bool store)
  {
    if (!ok_) return false;
    Entry e;
    e.name = name.toUtf8 ();
    e.crc = crc32 (data);
    e.usize = quint32 (data.size ());
    e.offset = quint32 (file_->pos ());
    auto const now = QDateTime::currentDateTime ();
    e.time = quint16 ((now.time ().hour () << 11) | (now.time ().minute () << 5) | (now.time ().second () / 2));
    e.date = quint16 (((now.date ().year () - 1980) << 9) | (now.date ().month () << 5) | now.date ().day ());
    // qCompress = 4 byte di lunghezza + flusso zlib (2 byte di intestazione ... 4 byte Adler-32):
    // in mezzo c'e' il deflate «grezzo» che vuole lo zip
    QByteArray body;
    e.method = 0;
    if (!store && data.size () > 64)
      {
        auto const z = qCompress (data, 6);
        if (z.size () > 10 && z.size () - 10 < data.size ())
          {
            body = z.mid (6, z.size () - 10);
            e.method = 8;
          }
      }
    if (!e.method) body = data;
    e.csize = quint32 (body.size ());

    QByteArray h;
    put32 (h, 0x04034b50u);
    put16 (h, 20);                 // versione necessaria
    put16 (h, 0x0800);             // nomi in UTF-8
    put16 (h, e.method);
    put16 (h, e.time);
    put16 (h, e.date);
    put32 (h, e.crc);
    put32 (h, e.csize);
    put32 (h, e.usize);
    put16 (h, quint16 (e.name.size ()));
    put16 (h, 0);
    h.append (e.name);
    if (file_->write (h) != h.size () || file_->write (body) != body.size ()) {ok_ = false; return false;}
    entries_.append (e);
    return true;
  }

  bool ZipWriter::close ()
  {
    if (!ok_) return false;
    auto const cdStart = quint32 (file_->pos ());
    QByteArray cd;
    for (auto const& e : entries_)
      {
        put32 (cd, 0x02014b50u);
        put16 (cd, 20);            // creato da
        put16 (cd, 20);            // versione necessaria
        put16 (cd, 0x0800);
        put16 (cd, e.method);
        put16 (cd, e.time);
        put16 (cd, e.date);
        put32 (cd, e.crc);
        put32 (cd, e.csize);
        put32 (cd, e.usize);
        put16 (cd, quint16 (e.name.size ()));
        put16 (cd, 0);             // extra
        put16 (cd, 0);             // commento
        put16 (cd, 0);             // disco
        put16 (cd, 0);             // attributi interni
        put32 (cd, 0);             // attributi esterni
        put32 (cd, e.offset);
        cd.append (e.name);
      }
    QByteArray end;
    put32 (end, 0x06054b50u);
    put16 (end, 0);
    put16 (end, 0);
    put16 (end, quint16 (entries_.size ()));
    put16 (end, quint16 (entries_.size ()));
    put32 (end, quint32 (cd.size ()));
    put32 (end, cdStart);
    put16 (end, 0);
    // IC8TEM-Claude (10/12, voce 153, revisione): con il disco pieno anche flush e chiusura possono fallire
    bool good = file_->write (cd) == cd.size () && file_->write (end) == end.size () && file_->flush ();
    file_->close ();
    good = good && file_->error () == QFileDevice::NoError;
    ok_ = false;
    return good;
  }

  // ------------------------------------------------------------------ CollaudoWindow
  CollaudoWindow::CollaudoWindow (QSettings * settings, std::function<QString ()> stationInfo,
                                  QString const& dataDir, QString const& allTxtDir, QWidget * parent)
    : QWidget {parent, Qt::Window}
    , settings_ {settings}
    , stationInfo_ {std::move (stationInfo)}
    , dataDir_ {dataDir}
    , allTxtDir_ {allTxtDir}
  {
    // IC8TEM-Claude (6/12, IC8TEM: «la finestra dei ping, pure con la schermata scura, rimane a sfondo chiaro»):
    // una QWidget finestra non e' QDialog/QMainWindow, il tema la riconosce da questa proprieta'
    setProperty ("nbmWindow", true);
    setAttribute (Qt::WA_StyledBackground);
    setWindowTitle (QStringLiteral ("Collaudo Multi Answer + MAP"));
    setAttribute (Qt::WA_DeleteOnClose, false);
    auto * top = new QVBoxLayout {this};
    auto * intro = new QLabel {QStringLiteral (
        "Prova i passi in aria, nell'ordine che preferisci. Per ognuno premi ✓ (va) o ✗ (non va) e, "
        "se serve, scrivi una nota. I risultati restano salvati anche se chiudi il programma. "
        "Alla fine premi «Prepara zip per Claude» e mandami il file."), this};
    intro->setWordWrap (true);
    top->addWidget (intro);

    auto * area = new QScrollArea {this};
    area->setWidgetResizable (true);
    auto * inner = new QWidget;
    auto * grid = new QGridLayout {inner};
    grid->setColumnStretch (0, 3);
    grid->setColumnStretch (3, 2);
    for (int i = 0; i < kStepCount; ++i)
      {
        auto * title = new QLabel {QStringLiteral ("<b>%1. %2</b><br><small>%3</small>")
                                     .arg (i + 1).arg (QString::fromUtf8 (kSteps[i].title).toHtmlEscaped (),
                                                       QString::fromUtf8 (kSteps[i].detail).toHtmlEscaped ()), inner};
        title->setWordWrap (true);
        title->setTextFormat (Qt::RichText);
        Step s;
        s.ok = new QToolButton {inner};
        s.ok->setText (QStringLiteral ("✓"));
        s.ok->setCheckable (true);
        s.ok->setToolTip (QStringLiteral ("Funziona"));
        s.ko = new QToolButton {inner};
        s.ko->setText (QStringLiteral ("✗"));
        s.ko->setCheckable (true);
        s.ko->setToolTip (QStringLiteral ("Non funziona"));
        s.note = new QLineEdit {inner};
        s.note->setPlaceholderText (QStringLiteral ("nota (facoltativa)"));
        s.when = new QLabel {inner};
        s.when->setMinimumWidth (60);
        grid->addWidget (title, i, 0);
        grid->addWidget (s.ok, i, 1);
        grid->addWidget (s.ko, i, 2);
        grid->addWidget (s.note, i, 3);
        grid->addWidget (s.when, i, 4);
        steps_.append (s);
        connect (s.ok, &QToolButton::clicked, this, [this, i] (bool on) {
            if (on) steps_[i].ko->setChecked (false);
            record (i);
          });
        connect (s.ko, &QToolButton::clicked, this, [this, i] (bool on) {
            if (on) steps_[i].ok->setChecked (false);
            record (i);
          });
        connect (s.note, &QLineEdit::editingFinished, this, [this, i] {record (i);});
      }
    area->setWidget (inner);
    top->addWidget (area, 1);

    top->addWidget (new QLabel {QStringLiteral ("Note generali (cosa hai visto, radio, banda, orari):"), this});
    general_ = new QPlainTextEdit {this};
    general_->setMaximumHeight (90);
    top->addWidget (general_);
    connect (general_, &QPlainTextEdit::textChanged, this, [this] {
        settings_->setValue (QStringLiteral ("NBM/Collaudo/NoteGenerali"), general_->toPlainText ());
      });

    auto * row = new QHBoxLayout;
    summary_ = new QLabel {this};
    row->addWidget (summary_, 1);
    auto * clear = new QPushButton {QStringLiteral ("Azzera"), this};
    auto * folder = new QPushButton {QStringLiteral ("Apri cartella"), this};
    auto * zip = new QPushButton {QStringLiteral ("Prepara zip per Claude"), this};
    zip->setDefault (true);
    row->addWidget (clear);
    row->addWidget (folder);
    row->addWidget (zip);
    top->addLayout (row);
    connect (clear, &QPushButton::clicked, this, [this] {reset ();});
    connect (folder, &QPushButton::clicked, this, [this] {
        QDir base {QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)};
        base.mkpath (QStringLiteral ("NBMODES-collaudo"));
        QDesktopServices::openUrl (QUrl::fromLocalFile (base.filePath (QStringLiteral ("NBMODES-collaudo"))));
      });
    connect (zip, &QPushButton::clicked, this, [this] {makeZip ();});

    load ();
    resize (760, 620);
  }

  void CollaudoWindow::load ()
  {
    for (int i = 0; i < steps_.size (); ++i)
      {
        auto const key = QStringLiteral ("NBM/Collaudo/Passo%1/").arg (i + 1, 2, 10, QChar ('0'));
        auto const esito = settings_->value (key + "Esito").toString ();
        steps_[i].ok->setChecked (esito == "ok");
        steps_[i].ko->setChecked (esito == "ko");
        steps_[i].note->setText (settings_->value (key + "Nota").toString ());
        steps_[i].when->setText (settings_->value (key + "Ora").toString ());
      }
    general_->blockSignals (true);
    general_->setPlainText (settings_->value (QStringLiteral ("NBM/Collaudo/NoteGenerali")).toString ());
    general_->blockSignals (false);
    updateSummary ();
  }

  void CollaudoWindow::record (int i)
  {
    auto const& s = steps_[i];
    auto const key = QStringLiteral ("NBM/Collaudo/Passo%1/").arg (i + 1, 2, 10, QChar ('0'));
    QString const esito = s.ok->isChecked () ? "ok" : s.ko->isChecked () ? "ko" : "";
    auto const oldEsito = settings_->value (key + "Esito").toString ();
    auto const oldNota = settings_->value (key + "Nota").toString ();
    if (esito == oldEsito && s.note->text () == oldNota) return;
    auto const when = QDateTime::currentDateTimeUtc ().toString ("dd/MM hh:mm") + "z";
    if (esito != oldEsito) s.when->setText (esito.isEmpty () ? QString {} : when);
    settings_->setValue (key + "Esito", esito);
    settings_->setValue (key + "Nota", s.note->text ());
    settings_->setValue (key + "Ora", s.when->text ());
    settings_->sync ();
    // nel registro dettagliato, cosi' si ritrova accanto alle righe MULTI ANSWER dello stesso momento
    LOG_INFO ("COLLAUDO passo " << (i + 1) << " (" << kSteps[i].title << "): "
              << (esito == "ok" ? "OK" : esito == "ko" ? "NON VA" : "da rifare")
              << (s.note->text ().isEmpty () ? std::string {} : " · nota: " + s.note->text ().toStdString ()));
    updateSummary ();
  }

  void CollaudoWindow::reset ()
  {
    if (QMessageBox::question (this, windowTitle (), QStringLiteral ("Azzero tutti i risultati e le note del collaudo?"))
        != QMessageBox::Yes) return;
    settings_->remove (QStringLiteral ("NBM/Collaudo"));
    settings_->sync ();
    LOG_INFO ("COLLAUDO: risultati azzerati");
    load ();
  }

  void CollaudoWindow::updateSummary ()
  {
    int ok = 0, ko = 0;
    for (auto const& s : steps_) {ok += s.ok->isChecked (); ko += s.ko->isChecked ();}
    summary_->setText (QStringLiteral ("Passi: %1 ✓ · %2 ✗ · %3 da fare").arg (ok).arg (ko).arg (steps_.size () - ok - ko));
  }

  QString CollaudoWindow::resultsText () const
  {
    QString t;
    QTextStream s {&t};
    auto const now = QDateTime::currentDateTime ();
    s << "COLLAUDO MIRATO Multi Answer + MAP\n"
      << "Preparato il " << now.toString ("dd/MM/yyyy hh:mm:ss") << " (UTC " << now.toUTC ().toString ("hh:mm:ss") << ")\n"
      << "Sistema: " << QSysInfo::prettyProductName () << " · Qt " << qVersion () << "\n";
    if (stationInfo_) s << stationInfo_ () << "\n";
    s << "\n";
    for (int i = 0; i < steps_.size (); ++i)
      {
        auto const& st = steps_[i];
        s << QString {"%1. "}.arg (i + 1, 2) << QString::fromUtf8 (kSteps[i].title) << "\n"
          << "    esito: " << (st.ok->isChecked () ? "OK" : st.ko->isChecked () ? "NON VA" : "non provato");
        if (!st.when->text ().isEmpty ()) s << " (" << st.when->text () << ")";
        s << "\n";
        if (!st.note->text ().isEmpty ()) s << "    nota: " << st.note->text () << "\n";
      }
    s << "\nNote generali:\n" << (general_->toPlainText ().trimmed ().isEmpty () ? QStringLiteral ("(nessuna)") : general_->toPlainText ().trimmed ()) << "\n";
    return t;
  }

  void CollaudoWindow::makeZip ()
  {
    // salva anche le note dei campi ancora in modifica
    for (int i = 0; i < steps_.size (); ++i) record (i);
    auto const now = QDateTime::currentDateTime ();
    QDir base {QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)};
    base.mkpath (QStringLiteral ("NBMODES-collaudo"));
    base.cd (QStringLiteral ("NBMODES-collaudo"));
    auto const zipPath = base.filePath (QStringLiteral ("collaudo_MA-MAP_") + now.toString ("yyyyMMdd_HHmmss") + ".zip");
    QApplication::setOverrideCursor (Qt::WaitCursor);
    LOG_INFO ("COLLAUDO: preparo lo zip " << QDir::toNativeSeparators (zipPath).toStdString ());

    ZipWriter zip {zipPath};
    QStringList added, cut;
    qint64 const maxBytes = 150ll * 1024 * 1024;   // per file: oltre, solo la coda (RAM dei PC vecchi)
    auto addFile = [&] (QString const& path, QString const& name) {
        bool wasCut = false;
        auto const data = readTail (path, maxBytes, &wasCut);
        if (zip.add (name, data)) added << name;
        if (wasCut) cut << name;
      };
    if (zip.isOpen ())
      {
        // 1) registro dettagliato completo: file attuale e quelli vecchi ruotati
        QDir const data {dataDir_};
        boost::log::core::get ()->flush ();   // voce 885: il registro si scrive a gruppi
        if (QFileInfo::exists (data.filePath ("NBMODES-verbose.log")))
          addFile (data.filePath ("NBMODES-verbose.log"), "NBMODES-verbose.log");
        QDir const rot {data.filePath ("verbose-logs")};
        for (auto const& fi : rot.entryInfoList ({"NBMODES-verbose*.log"}, QDir::Files, QDir::Time | QDir::Reversed))
          addFile (fi.absoluteFilePath (), "verbose-logs/" + fi.fileName ());
        // 2) ALL.TXT completo (e gli eventuali ALL_*.TXT)
        // IC8TEM-Claude (18/12, voce 497, revisione): dei mesi passati di ALL.TXT (ALL-AAAA-MM.TXT) solo l'ultimo: prima
        // era un file solo (al massimo 150 MB nello zip), dodici file sarebbero fino a 1,8 GB letti nel thread della finestra
        QDir const all {allTxtDir_};
        QRegularExpression const monthly {"^ALL-\\d{4}-\\d{2}(-\\d)?\\.TXT$", QRegularExpression::CaseInsensitiveOption};
        QFileInfo lastMonthly;
        for (auto const& fi : all.entryInfoList ({"ALL*.TXT"}, QDir::Files, QDir::Name))
          if (monthly.match (fi.fileName ()).hasMatch ()) lastMonthly = fi;
          else addFile (fi.absoluteFilePath (), fi.fileName ());
        if (lastMonthly.exists ()) addFile (lastMonthly.absoluteFilePath (), lastMonthly.fileName ());
        // 3) risultati (per ultimi: includono l'elenco di cio' che e' nello zip)
        auto text = resultsText ();
        text += "\nFile nello zip: " + added.join (", ") + "\n";
        if (!cut.isEmpty ()) text += "Troppo grandi, inclusa solo la parte finale (150 MB): " + cut.join (", ") + "\n";
        zip.add ("collaudo-risultati.txt", text.toUtf8 ());
      }
    bool const good = zip.close ();
    QApplication::restoreOverrideCursor ();
    auto const shown = QDir::toNativeSeparators (zipPath);
    LOG_INFO ("COLLAUDO: zip " << (good ? "pronto" : "NON riuscito") << " " << shown.toStdString ());
    if (!good)
      {
        QMessageBox::warning (this, windowTitle (), QStringLiteral ("Non riesco a scrivere lo zip:\n%1").arg (shown));
        return;
      }
    QMessageBox box {QMessageBox::Information, windowTitle (),
                     QStringLiteral ("Pronto. Manda a Claude questo file (non e' stato inviato nulla):\n%1").arg (shown),
                     QMessageBox::NoButton, this};
    auto * open = box.addButton (QStringLiteral ("Apri cartella"), QMessageBox::ActionRole);
    box.addButton (QMessageBox::Close);
    box.exec ();
    if (box.clickedButton () == open) QDesktopServices::openUrl (QUrl::fromLocalFile (base.absolutePath ()));
  }
}
