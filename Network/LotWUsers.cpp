#include "LotWUsers.hpp"

#include <exception>
#include <utility>

#include <QHash>
#include <algorithm>
#include <memory>
#include <vector>
#include <QString>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QFileInfo>
#include <QPointer>
#include <QSaveFile>
#include <QUrl>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QDebug>
#include <QFutureWatcher>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrentRun>
#include "qt_helpers.hpp"
#include "widgets/NbmTestNoNet.hpp"   // voce 492 terzo punto: niente download in prova
#include "Logger.hpp"
#include "FileDownload.hpp"
#include "Network/NbmLotwCsv.hpp"
#include "pimpl_impl.hpp"

#include "moc_LotWUsers.cpp"

namespace
{
  // NBMODES-IC8TEM: elenco compatto nominativo -> data dell'ultimo upload a LoTW.
  // Circa 200.000 nominativi: con QHash<QString, QDate> servivano ~20 MB, così ~3 MB
  // (hash a 64 bit del nominativo + giorno giuliano, vettore ordinato).
  // IC8TEM-Claude (11/12, voce 180 = T1 #12): la voce {quint64, qint32} occupava 16 byte (4 di riempimento):
  // ora due vettori paralleli, 12 byte a nominativo (238.810 righe del CSV di oggi: da 3,6 a 2,7 MB).
  class dictionary
  {
  public:
    static quint64 key (QString const& call)
    {
      quint64 h = 1469598103934665603ULL;
      for (auto ch : call) {h ^= quint64 (ch.toUpper ().unicode ()); h *= 1099511628211ULL;}
      return h;
    }
    // voce 550: stessa chiave per un nominativo gia' maiuscolo di A-Z, 0-9 e / (toUpper non lo cambia)
    static quint64 key (char const * call, int n)
    {
      quint64 h = 1469598103934665603ULL;
      for (int i = 0; i < n; ++i) {h ^= quint64 (static_cast<unsigned char> (call[i])); h *= 1099511628211ULL;}
      return h;
    }
    void add (QString const& call, QDate const& date) {v_.push_back ({key (call), qint32 (date.toJulianDay ())});}
    void add (char const * call, int n, QDate const& date) {v_.push_back ({key (call, n), qint32 (date.toJulianDay ())});}
    void finalize ()
    {
      // a parita' di nominativo vale l'ultima riga del CSV, come prima con users[call] = date
      std::stable_sort (v_.begin (), v_.end (), [] (E const& a, E const& b) {return a.k < b.k;});
      std::vector<E> out;
      out.reserve (v_.size ());
      for (auto const& e : v_)
        if (!out.empty () && out.back ().k == e.k) out.back () = e; else out.push_back (e);
      std::vector<E> {}.swap (v_);   // la lista di caricamento non serve piu'
      keys_.reserve (out.size ());
      days_.reserve (out.size ());
      for (auto const& e : out) {keys_.push_back (e.k); days_.push_back (e.jd);}
    }
    int size () const {return int (keys_.size ());}
    QDate find (QString const& call) const
    {
      auto const k = key (call);
      auto it = std::lower_bound (keys_.begin (), keys_.end (), k);
      return it != keys_.end () && *it == k ? QDate::fromJulianDay (days_[std::size_t (it - keys_.begin ())]) : QDate {};
    }
  private:
    struct E {quint64 k; qint32 jd;};
    std::vector<E> v_;              // solo durante il caricamento (nel thread del caricatore)
    std::vector<quint64> keys_;     // ordinati
    std::vector<qint32> days_;      // giorno giuliano, stesso indice di keys_
  };

  // IC8TEM-Claude (11/12, voce 180 = T1 #12): il QFuture del caricatore tiene una copia del risultato finche' non
  // parte il caricamento dopo: con l'elenco dentro load_result c'erano due elenchi interi in memoria. Ora il
  // risultato porta un puntatore condiviso: la copia nel QFuture e quella in uso sono lo stesso elenco.
  using shared_dictionary = std::shared_ptr<dictionary const>;
  struct load_result
  {
    shared_dictionary users;
    QString error;
  };

  // Upload times and any additional fields are not needed for date lookups.
  load_result load_dictionary (QString const& lotw_csv_file)
  {
    load_result result;
    try
      {
        auto users = std::make_shared<dictionary> ();
        QFile f {lotw_csv_file};
        if (!f.open (QFile::ReadOnly | QFile::Text))
          {
            result.error = QObject::tr ("Failed to open LotW users CSV file: '%1'").arg (f.fileName ());
            return result;
          }
        // IC8TEM-Claude (22/12, voce 550): le righe normali si leggono dai byte (NbmLotwCsv.hpp), le altre come prima.
        // Un file con il BOM (UTF-16 o UTF-8) lo legge tutto QTextStream, come prima.
        auto const head = f.peek (3);
        bool const bom = head.startsWith ("\xff\xfe") || head.startsWith ("\xfe\xff") || head.startsWith ("\xef\xbb\xbf")
          || head.startsWith (QByteArray (2, '\0'));
        auto const slow = [&users] (QString const& l)
          {
            auto const pos = l.indexOf (',');
            if (pos <= 0) return;
            auto const date_end = l.indexOf (',', pos + 1);
            auto const date_field = date_end < 0 ? l.mid (pos + 1) : l.mid (pos + 1, date_end - pos - 1);
            auto const call = l.left (pos).trimmed ();
            auto const date = QDate::fromString (date_field.trimmed (), "yyyy-MM-dd");
            if (!call.isEmpty () && date.isValid ()) users->add (call, date);
          };
        if (bom)
          {
            QTextStream s {&f};
            for (auto l = s.readLine (); !l.isNull (); l = s.readLine ()) slow (l);
          }
        else
          {
            while (!f.atEnd ())
              {
                auto const l = f.readLine ();
                if (l.isEmpty ()) break;   // errore di lettura: lo segnala f.error () sotto
                int n = l.size ();
                while (n > 0 && (l[n - 1] == '\n' || l[n - 1] == '\r')) --n;
                int call_size {0};
                QDate date;
                if (nbm::lotwFastLine (l.constData (), n, call_size, date)) users->add (l.constData (), call_size, date);
                else if (n > 0) slow (QString::fromLocal8Bit (l.constData (), n));
              }
          }
        users->finalize ();
        result.users = std::move (users);
        if (f.error () != QFileDevice::NoError)
          {
            result.error = QObject::tr ("Failed to read LotW users CSV file: '%1'").arg (f.fileName ());
          }
      }
    catch (std::exception const& e)
      {
        result.error = QString::fromUtf8 (e.what ());
      }
    return result;
  }
}

class LotWUsers::impl final
  : public QObject
{
  Q_OBJECT

public:
  impl (LotWUsers * self, QNetworkAccessManager * network_manager)
    : QObject {self}
    , self_ {self}
    , network_manager_ {network_manager}
    , url_valid_ {false}
    , redirect_count_ {0}
    , connected_ {false}
  {
    lotw_downloader_.setParent (this);
    connect (&loader_watcher_, &QFutureWatcher<load_result>::finished, this, [this] {
      loading_ = false;
      if (!pending_file_.isEmpty ())
        {
          if (active_generation_ == load_generation_)
            {
              auto result = loader_watcher_.result ();
              if (result.error.isEmpty ())
                {
                  // Keep the cached snapshot available while the downloaded file is parsed.
                  last_uploaded_ = std::move (result.users);
                }
            }
          auto const next_file = std::exchange (pending_file_, QString {});
          start_load (next_file);
          return;
        }
      if (active_generation_ != load_generation_)
        {
          if (!download_active_) Q_EMIT self_->load_finished ();
          return;
        }

      auto result = loader_watcher_.result ();
      auto const should_finish = !download_active_;
      QPointer<LotWUsers> owner {self_};
      if (result.error.isEmpty ())
        {
          last_uploaded_ = std::move (result.users);
          LOG_INFO (QString {"LotWUsers: Loaded %1 records from %2"}.arg (last_uploaded_->size ()).arg (active_file_));
          Q_EMIT owner->progress (QString {"Loaded %1 records from LotW."}.arg (last_uploaded_->size ()));
        }
      else
        {
          Q_EMIT owner->LotW_users_error (result.error);
        }
      if (owner && should_finish) Q_EMIT owner->load_finished ();
    });
  }

  void load (QString const& url, bool fetch, bool forced_fetch)
  {
    auto csv_file_name = csv_file_.fileName ();
    auto exists = QFileInfo::exists (csv_file_name);
    // IC8TEM-Claude (18/12, voce 492 terzo punto, IC8TEM: «niente download in prova»): in --test-mode l'elenco LoTW
    // non si scarica mai (avvio, aggiornamento quotidiano, pulsante): si legge il file che c'e', se c'e'
    auto const wanted = fetch && (!exists || forced_fetch);
    auto const downloading = nbm::testnet::lotwFetch (wanted, QStandardPaths::isTestModeEnabled ());
    if (wanted && !downloading)
      LOG_INFO ("LotW: --test-mode, elenco degli utenti LoTW non scaricato (prove senza internet)"
                << (exists ? ", si usa il file che c'e'" : ", nessun file"));
    auto const preserve_cache_load = downloading && exists && loading_ && active_file_ == csv_file_name
      && active_generation_ == load_generation_;
    if (!preserve_cache_load) ++load_generation_;
    pending_file_.clear ();
    download_active_ = false;
    abort ();                   // abort any active download
    if (downloading)
    {
      current_url_.setUrl(url);
      if (current_url_.isValid() && !QSslSocket::supportsSsl())
      {
        current_url_.setScheme("http");
      }
      redirect_count_ = 0;

      Q_EMIT self_->progress (QString("Starting download from %1").arg(url));

      lotw_downloader_.configure(network_manager_,
                                 url,
                                 csv_file_name,
                                 "WSJT-X LotW User Downloader");
      if (!connected_)
      {
        connect(&lotw_downloader_, &FileDownload::complete, this, [this] (QString const& file_name) {
            download_active_ = false;
            request_load (file_name);
        });
        connect(&lotw_downloader_, &FileDownload::download_error, this, [this] (QString const& msg) {
            LOG_INFO(QString{"LotWUsers: Error downloading LotW file: %1"}.arg(msg));
            Q_EMIT self_->LotW_users_error (msg);
        });
        connect(&lotw_downloader_, &FileDownload::load_finished, this, [this] {
            if (!download_active_) return;
            download_active_ = false;
            if (!loading_) Q_EMIT self_->load_finished ();
        });
        connect( &lotw_downloader_, &FileDownload::progress, [this] (QString const& msg) {
            Q_EMIT self_->progress (msg);
        });
        connected_ = true;
      }
        download_active_ = true;
        lotw_downloader_.start_download();
      }
    else
      {
        if (exists)
          {
            request_load (csv_file_name);
          }
        else if (wanted)
          {
            // voce 492 terzo punto: niente file e niente scaricamento in prova; il pulsante «Scarica» si riabilita
            // (dopo il ritorno: chi lo ha premuto lo disabilita subito dopo questa chiamata)
            QPointer<LotWUsers> owner {self_};
            QMetaObject::invokeMethod (this, [owner] {if (owner) Q_EMIT owner->load_finished ();}, Qt::QueuedConnection);
          }
      }
  }

  void abort ()
  {
    lotw_downloader_.abort();
  }

  void request_load (QString const& file_name)
  {
    if (loading_)
      {
        pending_file_ = file_name;
      }
    else
      {
        start_load (file_name);
      }
  }

  void start_load (QString const& file_name)
  {
    loading_ = true;
    active_generation_ = load_generation_;
    active_file_ = file_name;
    loader_watcher_.setFuture (QtConcurrent::run ([file_name] { return load_dictionary (file_name); }));
  }

  LotWUsers * self_;
  QNetworkAccessManager * network_manager_;
  QSaveFile csv_file_;
  bool url_valid_;
  QUrl current_url_;            // may be a redirect
  int redirect_count_;
  QPointer<QNetworkReply> reply_;
  QFutureWatcher<load_result> loader_watcher_ {this};
  bool loading_ {false};
  bool download_active_ {false};
  quint64 load_generation_ {0};
  quint64 active_generation_ {0};
  QString active_file_;
  QString pending_file_;
  shared_dictionary last_uploaded_;   // vuoto finche' non c'e' un caricamento riuscito
  nbm::LotwWindow window_;      // voce 827: giorni (di serie 365) oppure date
  FileDownload lotw_downloader_;
  bool connected_;
};

#include "LotWUsers.moc"

LotWUsers::LotWUsers (QNetworkAccessManager * network_manager, QObject * parent)
  : QObject {parent}
  , m_ {this, network_manager}
{

}

LotWUsers::~LotWUsers ()
{
}

void LotWUsers::set_local_file_path (QString const& path)
{
  m_->csv_file_.setFileName (path);
}

void LotWUsers::load (QString const& url, bool fetch, bool force_download)
{
  m_->load (url, fetch, force_download);
}

void LotWUsers::set_age_constraint (qint64 uploaded_since_days)
{
  m_->window_ = {};
  m_->window_.days = uploaded_since_days;
}

void LotWUsers::set_window (nbm::LotwWindow const& window)
{
  m_->window_ = window;
}

bool LotWUsers::user (QString const& call) const
{
  if (m_->last_uploaded_ && m_->last_uploaded_->size ())
    {
      auto const d = m_->last_uploaded_->find (call);
      if (d.isValid ())
        {
          return nbm::lotwCounts (d, QDateTime::currentDateTimeUtc ().date (), m_->window_);   // voce 827
        }
    }
  return false;
}

bool LotWUsers::busy () const
{
  return m_->loading_ || m_->download_active_;
}

int LotWUsers::size () const
{
  return m_->last_uploaded_ ? m_->last_uploaded_->size () : 0;
}
