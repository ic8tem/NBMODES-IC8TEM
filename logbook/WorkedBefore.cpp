#include "WorkedBefore.hpp"
#include "BandGroups.hpp"
#include <QMutex>
#include <QMutexLocker>
#include <QTime>

#include <algorithm>
#include <atomic>
#include <functional>
#include <limits>
#include <memory> // IC8TEM-Claude T1 (4/12): std::shared_ptr per il risultato del caricamento (vedi load_handle)
#include <stdexcept>
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/multi_index/key_extractors.hpp>
#include <boost/range/iterator_range.hpp>
#include <QCoreApplication>
#include <QtConcurrent/QtConcurrentRun>
#include <QFuture>
#include <QFutureWatcher>
#include <QChar>
#include <QString>
#include <QByteArray>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QBuffer>
#include <QFile>
#include <QHash>
#include <QLockFile>
#include <QTimer>
#include <QTextStream>
#include <QRegularExpression>
#include <QDateTime>
#include <QElapsedTimer> // IC8TEM-Claude (4/12, T1 misura): durata dei caricamenti nel log verboso
#include <QPointer>
#include <QSet>
#include <QVector>
#include "Configuration.hpp"
#include "PerformanceTrace.hpp"
#include "revision_utils.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "WorkedBeforeLoadState.hpp"
#include "widgets/NbmSafeResult.hpp"   // IC8TEM-Claude (22/12, voce 551)
#include "pimpl_impl.hpp"

#include "moc_WorkedBefore.cpp"

using namespace boost::multi_index;

//
// worked before set element
//
struct worked_entry
{
  explicit worked_entry (QString const& call, QString const& grid, QString const& band
                         , QString const& mode, AD1CCty::Record const& entity
                         , QDate const& date = {}, bool confirmed = false)
    : call_ {call}
    , grid_ {grid}
    , band_ {band}
    , mode_ {mode}
    , dxcc_country_ {entity.identity (AD1CCty::EntityView::DXCC).name}
    , wae_country_ {entity.identity (AD1CCty::EntityView::WAE).name}
    , continent_ {entity.continent}
    , CQ_zone_ {entity.CQ_zone}
    , ITU_zone_ {entity.ITU_zone}
  {
    add_date (date);
    confirmed_ = confirmed ? 1 : 0;
  }

  // Note a QSO_DATE for this entry (invalid dates are ignored).
  void add_date (QDate const& date) const
  {
    if (!date.isValid ()) return;
    auto const pos = std::lower_bound (dates_.begin (), dates_.end (), date);
    if (pos == dates_.end () || *pos != date) dates_.insert (pos, date);
  }

  // Worked on one of days; an empty set means on any date.
  bool worked_on (QSet<QDate> const& days) const
  {
    if (days.isEmpty ()) return true;
    for (auto const& date : dates_)
      {
        if (days.contains (date)) return true;
      }
    return false;
  }

  QString call_;
  QString grid_;
  QString band_;
  QString mode_;
  QString dxcc_country_;
  QString wae_country_;
  AD1CCty::Continent continent_;
  int CQ_zone_;
  int ITU_zone_;

  // Every QSO_DATE seen for this entry, sorted, no repeats (empty if the
  // records had none). Not part of the entry's identity or of any index, so
  // it may be updated in place; see insert_worked().
  mutable QVector<QDate> dates_;
  // NBMODES (finestra Locatori e DXCC): QSO uniti in questa voce e quanti confermati su LoTW
  mutable int qsos_ {1};
  mutable int confirmed_ {0};
};

// IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): e' l'identita' della voce; l'indice unico per nominativo
// qui sotto usa la stessa (tutti e nove i campi, confronto esatto delle QString), al posto dell'indice hash.
bool operator == (worked_entry const& lhs, worked_entry const& rhs)
{
  return
    lhs.continent_ == rhs.continent_  // check 1st as it is fast
    && lhs.CQ_zone_ == rhs.CQ_zone_   // ditto
    && lhs.ITU_zone_ == rhs.ITU_zone_ // ditto
    && lhs.call_ == rhs.call_         // check the rest in decreasing
    && lhs.grid_ == rhs.grid_         // domain size order to shortcut
    && lhs.dxcc_country_ == rhs.dxcc_country_
    && lhs.wae_country_ == rhs.wae_country_
    && lhs.band_ == rhs.band_
    && lhs.mode_ == rhs.mode_;
}

#if !defined (QT_NO_DEBUG_STREAM)
QDebug operator << (QDebug dbg, worked_entry const& e)
{
  QDebugStateSaver saver {dbg};
  dbg.nospace () << "worked_entry("
                 << e.call_ << ", "
                 << e.grid_ << ", "
                 << e.band_ << ", "
                 << e.mode_ << ", "
                 << e.dxcc_country_ << ", "
                 << e.wae_country_ << ", "
                 << e.continent_ << ", "
                 << e.CQ_zone_ << ", "
                 << e.ITU_zone_ << ", "
                 << e.dates_ << ')';
  return dbg;
}
#endif

// less then predidate for the Continent enum class, needed for
// ordered indexes
struct Continent_less
{
  bool operator () (AD1CCty::Continent lhs, AD1CCty::Continent rhs) const
  {
    return static_cast<int> (lhs) < static_cast<int> (rhs);
  }
};

// index tags
struct call_mode_band {};
struct grid_mode_band {};
struct dxcc_entity_mode_band {};
struct wae_entity_mode_band {};
struct continent_mode_band {};
struct CQ_zone_mode_band {};
struct ITU_zone_mode_band {};

// IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): prima c'erano un indice hash (unicita') e 14 indici
// ordinati, due per famiglia (X+modo+banda e X+banda): ~430 byte di nodo per voce, piu' ~8 di secchi hash, ~24 MB
// con un log da 50 mila voci sui PC da 4 GB. Ora 7 indici ordinati, uno per famiglia, con chiave X+modo+banda:
//  - «X» e «X+modo» sono prefissi della chiave (ricerca parziale, come prima);
//  - «X+banda su qualsiasi modo» scorre i modi distinti di X (salto con upper_bound, pochi passi: i modi di un log
//    sono una manciata) e cerca X+modo+banda per ciascuno: stessa risposta della vecchia ricerca X+banda anche per
//    continente, zone e DXCC, che hanno migliaia di voci per chiave (vedi worked_on_band_any_mode);
//  - l'unicita' la da' l'indice per nominativo, allungato a tutti e nove i campi della voce (stesso confronto esatto
//    di operator ==), al posto dell'indice hash. Le voci non si cancellano mai una per una (solo swap del database
//    intero), quindi l'ordine di scorrimento del database cambia ma nessuna risposta: chi scorre tutto (conteggi,
//    stati, conferme) somma o mette in insiemi.
// Nodo: ~80 byte di voce + 7 x 24 di indici = ~250 (prima ~430 + 8): ~190 byte in meno per voce, ~9 MB su 50 mila.
// Prove: test_worked_before_adif::queries_match_a_full_scan (ogni famiglia, ogni combinazione modo/banda).
typedef multi_index_container<
  worked_entry,
  indexed_by<
    // call+mode+band+grid+DXCC+WAE+continent+CQ+ITU: unique, so that a
    // worked entry is stored once (all of its fields make its identity);
    // call, call+mode and call+mode+band are prefix lookups
    ordered_unique<tag<call_mode_band>,
                   composite_key<worked_entry,
                                 member<worked_entry, QString, &worked_entry::call_>,
                                 member<worked_entry, QString, &worked_entry::mode_>,
                                 member<worked_entry, QString, &worked_entry::band_>,
                                 member<worked_entry, QString, &worked_entry::grid_>,
                                 member<worked_entry, QString, &worked_entry::dxcc_country_>,
                                 member<worked_entry, QString, &worked_entry::wae_country_>,
                                 member<worked_entry, AD1CCty::Continent, &worked_entry::continent_>,
                                 member<worked_entry, int, &worked_entry::CQ_zone_>,
                                 member<worked_entry, int, &worked_entry::ITU_zone_> >,
                   composite_key_compare<std::less<QString>, std::less<QString>, std::less<QString>
                                         , std::less<QString>, std::less<QString>, std::less<QString>
                                         , Continent_less, std::less<int>, std::less<int> > >,

    //
    // The following indexes are used to discover worked before stuff.
    //
    // They are ordered so as to support partial lookups and
    // non-unique because container inserts must be valid for all
    // indexes.
    //

    // grid+mode+band
    ordered_non_unique<tag<grid_mode_band>,
                       composite_key<worked_entry,
                                     member<worked_entry, QString, &worked_entry::grid_>,
                                     member<worked_entry, QString, &worked_entry::mode_>,
                                     member<worked_entry, QString, &worked_entry::band_> > >,
    // DXCC country+mode+band
    ordered_non_unique<tag<dxcc_entity_mode_band>,
                       composite_key<worked_entry,
                                     member<worked_entry, QString, &worked_entry::dxcc_country_>,
                                     member<worked_entry, QString, &worked_entry::mode_>,
                                     member<worked_entry, QString, &worked_entry::band_> > >,
    // WAE country+mode+band
    ordered_non_unique<tag<wae_entity_mode_band>,
                       composite_key<worked_entry,
                                     member<worked_entry, QString, &worked_entry::wae_country_>,
                                     member<worked_entry, QString, &worked_entry::mode_>,
                                     member<worked_entry, QString, &worked_entry::band_> > >,
    // continent+mode+band
    ordered_non_unique<tag<continent_mode_band>,
                       composite_key<worked_entry,
                                     member<worked_entry, AD1CCty::Continent, &worked_entry::continent_>,
                                     member<worked_entry, QString, &worked_entry::mode_>,
                                     member<worked_entry, QString, &worked_entry::band_> >,
                       composite_key_compare<Continent_less, std::less<QString>, std::less<QString> > >,
    // CQ-zone+mode+band
    ordered_non_unique<tag<CQ_zone_mode_band>,
                       composite_key<worked_entry,
                                     member<worked_entry, int, &worked_entry::CQ_zone_>,
                                     member<worked_entry, QString, &worked_entry::mode_>,
                                     member<worked_entry, QString, &worked_entry::band_> > >,
    // ITU-zone+mode+band
    ordered_non_unique<tag<ITU_zone_mode_band>,
                       composite_key<worked_entry,
                                     member<worked_entry, int, &worked_entry::ITU_zone_>,
                                     member<worked_entry, QString, &worked_entry::mode_>,
                                     member<worked_entry, QString, &worked_entry::band_> > > >
  > worked_before_database_type;

namespace
{
  // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): «X lavorato su questa banda, in qualsiasi modo» con il
  // solo indice X+modo+banda. Vero se e solo se esiste una voce con X e banda uguali: ogni voce cosi' ha un modo
  // fra quelli di X, e per ogni modo distinto di X si cerca X+modo+banda (confronti esatti, come la vecchia ricerca
  // sull'indice X+banda). Poi si salta a dopo l'ultimo X+modo: tanti passi quanti i modi distinti di X.
  template <typename Index, typename Key>
  bool worked_on_band_any_mode (Index const& index, Key const& key, QString const& band)
  {
    auto it = index.lower_bound (std::make_tuple (key));
    auto const end = index.upper_bound (std::make_tuple (key));
    while (it != end)
      {
        QString const mode {it->mode_};
        if (index.find (std::make_tuple (key, mode, band)) != index.end ()) return true;
        it = index.upper_bound (std::make_tuple (key, mode));
      }
    return false;
  }
}

namespace nbm
{
  namespace
  {
    QMutex& cutoffMutex () {static QMutex m; return m;}
    QDateTime& cutoffValue () {static QDateTime v; return v;}
  }
  void setWorkedCutoffUtc (QDateTime const& t) {QMutexLocker l {&cutoffMutex ()}; cutoffValue () = t;}
  QDateTime workedCutoffUtc () {QMutexLocker l {&cutoffMutex ()}; return cutoffValue ();}
  namespace
  {
    QString& filterCall () {static QString v; return v;}
    QDateTime& filterFrom () {static QDateTime v; return v;}
  }
  bool setWorkedFilter (QString const& call, QDateTime const& from)
  {
    QMutexLocker l {&cutoffMutex ()};
    auto const c = call.trimmed ().toUpper ();
    if (c == filterCall () && from == filterFrom ()) return false;
    filterCall () = c;
    filterFrom () = from;
    return true;
  }
  QString workedFilterCall () {QMutexLocker l {&cutoffMutex ()}; return filterCall ();}
  QDateTime workedFilterFrom () {QMutexLocker l {&cutoffMutex ()}; return filterFrom ();}
  QDateTime parseLogResetUtc (QString const& text)
  {
    QString digits;
    for (auto const c : text) if (c.isDigit ()) digits += c;
    if (digits.size () < 8) return {};
    digits = digits.left (14).leftJustified (14, QLatin1Char ('0'));
    auto t = QDateTime::fromString (digits, QStringLiteral ("yyyyMMddHHmmss"));
    if (!t.isValid ()) return {};
    t.setTimeSpec (Qt::UTC);
    return t;
  }
  QDateTime logResetFrom (QString const& filterFrom, bool fictOn, QString const& fictWhen)
  {
    auto from = parseLogResetUtc (filterFrom);
    if (fictOn)
      {
        auto const fict = parseLogResetUtc (fictWhen);
        if (fict.isValid () && (!from.isValid () || fict > from)) from = fict;
      }
    return from;
  }
}

namespace
{
  // Insert an entry, or, if an equal entry is already there, add its QSO
  // dates to that one.
  void insert_worked (worked_before_database_type& worked, worked_entry const& entry)
  {
    // IC8TEM-Claude (11/12, voce 180 = T1 #10, solo la parte sicura del punto): banda e modo arrivano dall'ADIF come
    // stringhe nuove per ogni QSO (~50 byte di memoria ciascuna anche per «20m» o «FT8»). Una copia condivisa per
    // valore (QString e' a condivisione implicita, il contatore e' atomico): stessi confronti e stessi indici, meno
    // memoria. Un insieme solo, con un mutex: il caricamento gira in un thread a parte, i QSO nuovi nel thread
    // della GUI (niente thread_local: con MinGW/winpthreads i distruttori a fine thread sono delicati). Poche decine
    // di voci.
    static QMutex shared_mutex;
    static QSet<QString> shared_texts;
    auto const share = [] (QString const& s) {
      QMutexLocker lock {&shared_mutex};
      auto it = shared_texts.constFind (s);
      if (it == shared_texts.cend ()) it = shared_texts.insert (s);
      return *it;
    };
    worked_entry shared_entry {entry};
    shared_entry.band_ = share (entry.band_);
    shared_entry.mode_ = share (entry.mode_);
    auto const result = worked.insert (std::move (shared_entry));   // revisione: una copia in meno per QSO
    if (!result.second)
      {
        for (auto const& date : entry.dates_) result.first->add_date (date);
        result.first->qsos_ += entry.qsos_;
        result.first->confirmed_ += entry.confirmed_;
      }
  }

  // Exception class suitable for using with QtConcurrent across
  // thread boundaries
  class LoaderException final
    : public QException
  {
  public:
    LoaderException (std::exception const& e) : error_ {e.what ()} {}
    QString error () const {return error_;}
    void raise () const override {throw *this;}
    LoaderException * clone () const override {return new LoaderException {*this};}
  private:
    QString error_;
  };

  struct LoadCancelled {};

  void check_load_cancelled (std::atomic_bool const& stop, char const * checkpoint)
  {
#ifdef WSJT_WORKED_BEFORE_LOAD_CHECKPOINT
    WSJT_WORKED_BEFORE_LOAD_CHECKPOINT (checkpoint, stop);
#else
    Q_UNUSED (checkpoint);
#endif
    if (stop.load (std::memory_order_relaxed)) throw LoadCancelled {};
  }

  bool used_adif_field (QString const& name)
  {
    return name == "CALL" || name == "BAND" || name == "MODE" || name == "SUBMODE"
      || name == "GRIDSQUARE" || name == "QSO_DATE" || name == "TIME_ON"
      // NBMODES (1/12, come JTDX): filtro del log per nominativo usato
      || name == "STATION_CALLSIGN" || name == "OPERATOR"
      // NBMODES: conferme LoTW (finestra Locatori e DXCC, «solo confermati»)
      || name == "LOTW_QSL_RCVD" || name == "QSL_RCVD" || name == "APP_LOTW_RXQSL"
      || name == "APP_LOTW_MODEGROUP" || name == "APP_LOTW_QSO_TIMESTAMP";
  }

  struct adif_field
  {
    QString name;
    int data_start;
    int end;
    bool valid_length {false};
    bool needs_more {false};
    bool recover_boundary {false};
    bool valid_type {true};
    bool non_ascii {false};
  };

  // Consume a payload, request more input, or flag an untrusted boundary;
  // valid_length separately identifies descriptors without a usable length.
  adif_field read_adif_field (QString const& input, int position, int closing, bool at_eof,
                            std::atomic_bool const& stop, bool character_lengths = false,
                            quint64 length_limit = std::numeric_limits<quint64>::max ())
  {
    check_load_cancelled (stop, character_lengths ? "field_characters" : "field");
    auto descriptor = input.mid (position + 1, closing - position - 1);
    auto delimiter = descriptor.indexOf (QChar {':'});
    adif_field field {descriptor.left (delimiter).toUpper (), closing + 1, closing + 1};
    if (delimiter < 0) return field;
    static QRegularExpression const field_name {QStringLiteral ("\\A[A-Z][A-Z0-9_]*\\z")};
    if (!field_name.match (field.name).hasMatch ()) return field;
    auto type_delimiter = descriptor.indexOf (QChar {':'}, delimiter + 1);
    if (type_delimiter >= 0)
      {
        field.valid_type = descriptor.size () == type_delimiter + 2;
        if (field.valid_type)
          {
            auto type = descriptor[type_delimiter + 1].toUpper ();
            field.valid_type = type >= QChar {'A'} && type <= QChar {'Z'};
          }
      }
    auto length_text = descriptor.mid (delimiter + 1,
      (type_delimiter < 0 ? descriptor.size () : type_delimiter) - delimiter - 1);
    bool digits {!length_text.isEmpty ()};
    int characters {0};
    for (auto character : length_text)
      {
        if (!(characters++ % 4096)) check_load_cancelled (stop, "field_length");
        digits = digits && character >= QChar {'0'} && character <= QChar {'9'};
      }
    bool ok {false};
    auto length = digits ? length_text.toULongLong (&ok) : 0;
    if (!ok) return field;
    field.valid_length = true;
    if (length > length_limit)
      {
        field.recover_boundary = true;
        return field;
      }

    bool const used = used_adif_field (field.name);
    if (used && character_lengths)
      {
        auto opening = input.indexOf ('<', field.data_start);
        if (opening >= 0 && static_cast<quint64> (opening - field.data_start) < length)
          {
            field.recover_boundary = true;
            return field;
          }
      }
    quint64 bytes {0};
    int end = field.data_start;
    characters = 0;
    while (!character_lengths && end < input.size () && bytes < length)
      {
        if (!(characters++ % 4096)) check_load_cancelled (stop, "field_data");
        auto character = input[end++].unicode ();
        if (used && character == '<')
          {
            field.recover_boundary = true;
            return field;
          }
        field.non_ascii = field.non_ascii || character > 127;
        if (QChar::isHighSurrogate (character))
          {
            if (end == input.size () && !at_eof)
              {
                field.needs_more = true;
                return field;
              }
            if (end < input.size () && input[end].isLowSurrogate ())
              {
                ++end;
                bytes += 4;
                continue;
              }
          }
        bytes += character < 0x80 ? 1 : character < 0x800 ? 2 : 3;
      }
    if (character_lengths || bytes != length)
      {
        if (length > static_cast<quint64> (input.size () - field.data_start))
          {
            field.needs_more = !at_eof;
            field.recover_boundary = true;
            return field;
          }
        // Some exporters count decoded characters in UTF-8 ADI fields.
        end = field.data_start + static_cast<int> (length);
      }

    auto opening = input.lastIndexOf (QChar {'<'}, end - 1);
    if (opening >= field.data_start)
      {
        auto tag_closing = input.indexOf (QChar {'>'}, opening + 1);
        if (tag_closing < 0 && !at_eof)
          {
            field.needs_more = true;
            return field;
          }
        if (tag_closing >= end)
          {
            static QRegularExpression const pattern {
              QStringLiteral ("\\A(?:EO[HR]|[A-Z][A-Z0-9_]*:[0-9]+(?::[A-Z])?)\\z"),
              QRegularExpression::CaseInsensitiveOption};
            if (pattern.match (input.mid (opening + 1, tag_closing - opening - 1)).hasMatch ())
              {
                if (!character_lengths && static_cast<quint64> (end - field.data_start) < length)
                  {
                    // A byte endpoint inside a tag can be character-counted field data.
                    // Resolve it before exposing embedded delimiters to boundary recovery.
                    auto characters = read_adif_field (input, position, closing, at_eof, stop, true);
                    characters.non_ascii = characters.non_ascii || field.non_ascii;
                    if (characters.needs_more || !characters.recover_boundary) return characters;
                  }
                field.recover_boundary = true;
                return field;
              }
          }
      }
    if (end == input.size () && !at_eof)
      {
        field.needs_more = true;
        return field;
      }
    auto payload = input.mid (field.data_start, end - field.data_start);
    bool const middle_of_token = end < input.size () && input[end] != QChar {'<'} && !input[end].isSpace ();
    bool cuts_used_value {false};
    if (!used && middle_of_token && opening >= field.data_start)
      {
        auto closing = input.indexOf ('>', opening + 1);
        auto name = input.mid (opening + 1, closing - opening - 1).section (':', 0, 0).toUpper ();
        if (closing >= 0 && closing + 1 < end && used_adif_field (name))
          {
            auto embedded = read_adif_field (input, opening, closing, at_eof, stop, character_lengths, length_limit);
            field.non_ascii = field.non_ascii || embedded.non_ascii;
            if (embedded.needs_more)
              {
                field.needs_more = true;
                return field;
              }
            cuts_used_value = embedded.valid_length && embedded.valid_type
              && !embedded.recover_boundary && embedded.end > end;
          }
      }
    if ((used && (payload.contains ('<') || middle_of_token))
        || (!used && middle_of_token && (payload.contains ("<EOR>", Qt::CaseInsensitive) || cuts_used_value)))
      {
        if (!used && !character_lengths && static_cast<quint64> (end - field.data_start) < length)
          {
            auto characters = read_adif_field (input, position, closing, at_eof, stop, true);
            characters.non_ascii = characters.non_ascii || field.non_ascii;
            if (characters.needs_more || !characters.recover_boundary) return characters;
          }
        field.recover_boundary = true;
        return field;
      }
    field.end = end;
    return field;
  }

  bool adif_free_text (QString const& input, int position, int end)
  {
    auto descriptor = input.mid (position + 1, end - position - 1);
    static QRegularExpression const field {QStringLiteral ("\\A[A-Za-z][A-Za-z0-9_]*:")};
    static QRegularExpression const url {QStringLiteral ("\\A[A-Za-z][A-Za-z0-9+.-]*://")};
    return !field.match (descriptor).hasMatch () || url.match (descriptor).hasMatch ();
  }

  struct adif_scan_cursor
  {
    int position {0};
    bool non_ascii {false};
    quint64 length_limit {std::numeric_limits<quint64>::max ()};
    bool include_header {false};
    qint64 buffer_offset {0};
  };

  int find_adif_tag (QString const& input, QString const& tag, int start, int& tag_end, bool at_eof,
                    std::atomic_bool const& stop, bool character_lengths = false,
                    adif_scan_cursor * cursor = nullptr)
  {
    check_load_cancelled (stop, character_lengths ? "tag_characters" : "tag");
    int position {cursor ? cursor->position : start};
    while ((position = input.indexOf (QChar {'<'}, position)) >= 0)
      {
        check_load_cancelled (stop, "tag");
        auto closing = input.indexOf (QChar {'>'}, position + 1);
        auto opening = input.indexOf (QChar {'<'}, position + 1);
        if (opening >= 0 && (closing < 0 || opening < closing))
          {
            position = opening;
            continue;
          }
        if (cursor) cursor->position = position;
        if (closing < 0) return -1;
        auto descriptor = input.mid (position + 1, closing - position - 1);
        if (descriptor.compare (tag, Qt::CaseInsensitive) == 0
            || (cursor && cursor->include_header && descriptor.compare ("EOH", Qt::CaseInsensitive) == 0))
          {
            tag_end = closing + 1;
            return position;
          }
        auto length_limit = std::numeric_limits<quint64>::max ();
        if (cursor)
          {
            // Decoded offsets undercount consumed UTF-8 bytes, giving a safe
            // upper bound for either supported interpretation of field length.
            auto consumed = static_cast<quint64> (cursor->buffer_offset) + closing + 1;
            length_limit = cursor->length_limit - std::min (cursor->length_limit, consumed);
          }
        auto field = read_adif_field (input, position, closing, at_eof, stop, character_lengths, length_limit);
        if (cursor) cursor->non_ascii = cursor->non_ascii || field.non_ascii;
        if (field.needs_more) return -1;
        position = field.recover_boundary ? field.data_start : field.end;
        if (cursor) cursor->position = position;
      }
    if (cursor) cursor->position = input.size ();
    return -1;
  }

  struct adif_issue
  {
    int position;
    QString field;
    QString reason;
    QString descriptor;
  };

  struct adif_record
  {
    QHash<QString, QString> fields;
    QVector<adif_issue> issues;
    quint64 warning_count {0};
    bool partial {false};
    bool contact {false};

    QString mode () const
    {
      auto value = fields.value ("MODE").toUpper ();
      return value.isEmpty () || value == "MFSK" ? fields.value ("SUBMODE").toUpper () : value;
    }
  };

  adif_record inspect_adif_record (QString const& input, std::atomic_bool const& stop,
                                   bool character_lengths = false, bool header = false)
  {
    adif_record record;
    auto warn = [&] (int position, QString const& field, QString const& reason) {
      check_load_cancelled (stop, "recovery");
      ++record.warning_count;
      if (record.issues.size () < 20)
        record.issues.append ({position, field, reason,
          input.mid (position, 160).section ('>', 0, 0).simplified () + '>'});
    };
    bool call_seen {false};
    bool frozen {false};
    QSet<QString> damaged_fields;
    int position {0};
    while ((position = input.indexOf (QChar {'<'}, position)) >= 0)
      {
        check_load_cancelled (stop, "record_field");
        auto closing = input.indexOf (QChar {'>'}, position + 1);
        auto opening = input.indexOf (QChar {'<'}, position + 1);
        bool const unterminated = closing < 0 || (opening >= 0 && opening < closing);
        auto descriptor_end = unterminated ? (opening < 0 ? input.size () : opening) : closing;
        auto descriptor = input.mid (position + 1, descriptor_end - position - 1);
        auto name = descriptor.section (':', 0, 0).toUpper ();
        if (!unterminated && (name == "EOR" || (header && name == "EOH"))
            && !descriptor.contains (':')) break;
        bool const used = !header && used_adif_field (name);
        record.contact = record.contact || used;
        if (used && name == "CALL")
          {
            if (call_seen)
              {
                frozen = true;
                record.partial = true;
                warn (position, name, QCoreApplication::translate ("WorkedBefore", "Repeated CALL (possible missing <EOR>); later fields ignored"));
              }
            call_seen = true;
          }
        if (unterminated)
          {
            if (used || !adif_free_text (input, position, descriptor_end))
              {
                warn (position, name, QCoreApplication::translate ("WorkedBefore", "Unterminated ADIF descriptor"));
                if (used && !frozen) damaged_fields.insert (name);
              }
            if (opening < 0) break;
            position = opening;
            continue;
          }
        auto field = read_adif_field (input, position, closing, true, stop, character_lengths);
        if (!used && !field.valid_length && adif_free_text (input, position, closing))
          {
            position = closing + 1;
            continue;
          }
        if (!field.valid_length || field.recover_boundary)
          {
            warn (position, name, QCoreApplication::translate ("WorkedBefore", "Unreadable ADIF field length; scanning resumes at the next descriptor"));
            if (used && !frozen) damaged_fields.insert (name);
          }
        else
          {
            if (!field.valid_type)
              warn (position, name, QCoreApplication::translate ("WorkedBefore", "Malformed datatype suffix; declared payload length retained"));
            if (used && !frozen)
              {
                auto value = input.mid (field.data_start, field.end - field.data_start);
                if (!record.fields.contains (name)) record.fields.insert (name, value);
                else if (record.fields.value (name) != value)
                  warn (position, name, QCoreApplication::translate ("WorkedBefore", "Conflicting duplicate field; first readable value retained"));
              }
          }
        position = field.recover_boundary ? field.data_start : field.end;
      }
    for (auto const& name : damaged_fields)
      if (!record.fields.contains (name)) record.partial = true;
    return record;
  }

  QDate adif_record_date (QByteArray const& record)
  {
    std::atomic_bool const no_stop {false};
    auto parsed = inspect_adif_record (QString::fromUtf8 (record), no_stop);
    auto date = QDate::fromString (parsed.fields.value ("QSO_DATE"), "yyyyMMdd");
    return date.isValid () ? date : QDateTime::currentDateTimeUtc ().date ();
  }

  enum class source_status {Complete, Warnings, Incomplete, Failed};

  struct adif_diagnostic
  {
    qint64 line;
    QString field;
    QString reason;
    QString descriptor;
    QString outcome;
    QString call;
  };

  struct source_result
  {
    worked_before_database_type worked;
    QString error;
    source_status status {source_status::Complete};
    quint64 imported_records {0};
    quint64 partial_records {0};
    quint64 rejected_records {0};
    quint64 unfinished_tails {0};
    quint64 diagnostic_count {0};
    QVector<adif_diagnostic> diagnostics;
    bool stopped {false};
  };

  source_result loader (QString const& path, AD1CCty const * prefixes,
                        PerformanceTrace::RunId run, std::atomic_bool const& stop,
                        QByteArray const * data = nullptr, bool pending_append = false)
  {
    check_load_cancelled (stop, "file");
    PerformanceTrace::Phase parse {run, "logbook.parse"};
    source_result result;
    auto& worked = result.worked;
    try
      {
        QFile inputFile {path};
        QBuffer memory;
        QIODevice * device = &inputFile;
        bool opened {false};
        if (data)
          {
            memory.setData (*data);
            device = &memory;
            opened = memory.open (QIODevice::ReadOnly);
          }
        else
          {
            opened = inputFile.open (QFile::ReadOnly);
          }
        if (opened)
          {
            check_load_cancelled (stop, "file_opened");
            if (device->size ())
              {
                QTextStream in {device};
                in.setCodec ("UTF-8");
                QString buffer;
                // A growing append can end inside a valid field payload.
                auto length_limit = pending_append ? std::numeric_limits<quint64>::max () : static_cast<quint64> (device->size ());
                qint64 buffer_line {1};
                qint64 buffer_offset {0};
                auto discard = [&] (int count) {
                  buffer_line += buffer.left (count).count ('\n');
                  buffer_offset += count;
                  buffer.remove (0, count);
                };
                auto diagnose = [&] (int position, QString const& field, QString const& reason,
                                     QString const& descriptor, QString const& outcome, QString const& call = QString {}) {
                  ++result.diagnostic_count;
                  if (result.diagnostics.size () < 20)
                    result.diagnostics.append ({buffer_line + buffer.left (position).count ('\n'),
                                                field, reason, descriptor, outcome, call});
                };
                constexpr int read_chunk_size {64 * 1024};
                bool eof {false};
                auto read_more = [&] {
                  check_load_cancelled (stop, "read");
                  auto chunk = in.read (read_chunk_size);
                  check_load_cancelled (stop, "read_complete");
                  length_limit = std::max (length_limit, static_cast<quint64> (device->size ()));
                  buffer += chunk;
                  eof = chunk.isEmpty ();
                };
                int first_character {0};
                while (true)
                  {
                    first_character = 0;
                    while (first_character < buffer.size () && buffer[first_character].isSpace ())
                      {
                        if (!(first_character % 4096)) check_load_cancelled (stop, "whitespace");
                        ++first_character;
                      }
                    if (first_character < buffer.size () || eof) break;
                    discard (buffer.size ());
                    read_more ();
                  }
                bool const header_required = first_character < buffer.size () && buffer[first_character] != QChar {'<'};
                bool initial {true};
                int buffer_start {0};
                adif_scan_cursor cursor;
                while (true)
                  {
                    cursor.length_limit = length_limit;
                    cursor.buffer_offset = buffer_offset;
                    cursor.include_header = initial;
                    auto tag = initial && header_required ? "EOH" : "EOR";
                    int record_end {0};
                    bool character_lengths {false};
                    auto boundary = find_adif_tag (buffer, tag, buffer_start, record_end, eof && !pending_append, stop, false, &cursor);
                    if (boundary < 0 && !eof)
                      {
                        read_more ();
                        continue;
                      }
                    auto is_header = [&] (int end) {
                      return initial && end >= 5 && buffer.mid (end - 5, 5).compare ("<EOH>", Qt::CaseInsensitive) == 0;
                    };
                    auto text = buffer.mid (buffer_start, boundary < 0 ? -1 : record_end - buffer_start);
                    auto record = inspect_adif_record (text, stop, false, is_header (record_end));
                    if (cursor.non_ascii && (boundary < 0 || record.warning_count))
                      {
                        int fallback_end {0};
                        adif_scan_cursor fallback_cursor;
                        fallback_cursor.position = buffer_start;
                        fallback_cursor.include_header = initial;
                        fallback_cursor.length_limit = length_limit;
                        fallback_cursor.buffer_offset = buffer_offset;
                        auto fallback = find_adif_tag (buffer, tag, buffer_start, fallback_end, eof && !pending_append, stop, true, &fallback_cursor);
                        while (fallback < 0 && !eof)
                          {
                            read_more ();
                            fallback_cursor.length_limit = length_limit;
                            fallback = find_adif_tag (buffer, tag, buffer_start, fallback_end, eof && !pending_append, stop, true, &fallback_cursor);
                          }
                        if (fallback >= 0)
                          {
                            auto alternative = inspect_adif_record (buffer.mid (buffer_start, fallback_end - buffer_start), stop, true, is_header (fallback_end));
                            if (boundary < 0 || alternative.warning_count < record.warning_count)
                              {
                                record = alternative;
                                record_end = fallback_end;
                                boundary = fallback;
                                character_lengths = true;
                              }
                          }
                      }
                    if (boundary < 0)
                      {
                        if ((initial && header_required)
                            || text.contains (QRegularExpression {QStringLiteral ("<[A-Za-z][A-Za-z0-9_]*(?::|$)")}))
                          {
                            ++result.unfinished_tails;
                            result.status = source_status::Incomplete;
                            diagnose (std::max (buffer_start, buffer.indexOf ('<', buffer_start)), {}, QCoreApplication::translate ("WorkedBefore", "Incomplete ADIF header or record"), {},
                                      QCoreApplication::translate ("WorkedBefore", "Unfinished tail not imported; end of file reached"));
                          }
                        break;
                      }
                    bool const header = is_header (record_end);
                    auto call = record.fields.value ("CALL");
                    auto outcome = QCoreApplication::translate ("WorkedBefore", "Header read with warnings");
                    if (!header)
                      {
                        check_load_cancelled (stop, character_lengths ? "record_characters" : "record");
                        bool const before_cutoff = [&record] {
                            // NBMODES-IC8TEM: annullamento fittizio del log (FT8 Activity): i QSO
                            // precedenti alla data/ora scelta non contano come "gia' lavorato"
                            // 1/12 (JTDX «Filter logbook starting from date/time»): vale la data piu' recente
                            auto cutoff = nbm::workedCutoffUtc ();
                            auto const from = nbm::workedFilterFrom ();
                            if (from.isValid () && (!cutoff.isValid () || from > cutoff)) cutoff = from;
                            if (!cutoff.isValid ()) return false;
                            auto const date = QDate::fromString (record.fields.value ("QSO_DATE"), "yyyyMMdd");
                            if (!date.isValid ()) return false;
                            auto t = record.fields.value ("TIME_ON").left (6);
                            while (t.size () < 6) t += '0';
                            auto const time = QTime::fromString (t, "hhmmss");
                            return QDateTime {date, time.isValid () ? time : QTime {0, 0}, Qt::UTC} < cutoff;
                          } ();
                        if (!call.trimmed ().isEmpty () && before_cutoff)
                          {
                            outcome = QCoreApplication::translate ("WorkedBefore", "Contact before the log reset time (FT8 Activity)");
                          }
                        else if (!call.trimmed ().isEmpty () && [&record] {
                            // 1/12 (JTDX «Use current callsign»): QSO fatti con un altro nominativo non contano
                            auto const mine = nbm::workedFilterCall ();
                            if (mine.isEmpty ()) return false;
                            auto station = record.fields.value ("STATION_CALLSIGN").trimmed ().toUpper ();
                            if (station.isEmpty ()) station = record.fields.value ("OPERATOR").trimmed ().toUpper ();
                            return !station.isEmpty () && station != mine;
                          } ())
                          {
                            outcome = QCoreApplication::translate ("WorkedBefore", "Contact made with another callsign (log filter)");
                          }
                        else if (!call.trimmed ().isEmpty ())
                          {
                            // conferma LoTW: nel log (LOTW_QSL_RCVD=Y) oppure nel rapporto scaricato da LoTW
                            // (lotwreport.adi: QSL_RCVD=Y con i campi APP_LoTW_*). I QSO del rapporto LoTW
                            // confermano ma non si contano due volte (30/11)
                            bool const lotwReport = record.fields.contains ("APP_LOTW_RXQSL") || record.fields.contains ("APP_LOTW_QSO_TIMESTAMP")
                              || record.fields.contains ("APP_LOTW_MODEGROUP");
                            bool const confirmed = record.fields.value ("LOTW_QSL_RCVD").trimmed ().toUpper ().startsWith ('Y')
                              || (lotwReport && record.fields.value ("QSL_RCVD").trimmed ().toUpper ().startsWith ('Y'));
                            worked_entry e {call.toUpper (), record.fields.value ("GRIDSQUARE").left (4).toUpper (),
                              record.fields.value ("BAND").toUpper (), record.mode (), prefixes->lookup (call),
                              QDate::fromString (record.fields.value ("QSO_DATE"), "yyyyMMdd"), confirmed};
                            if (lotwReport) e.qsos_ = 0;
                            insert_worked (worked, e);
                            ++result.imported_records;
                            if (record.partial) ++result.partial_records;
                            outcome = record.partial ? QCoreApplication::translate ("WorkedBefore", "Contact imported with unavailable fields")
                              : QCoreApplication::translate ("WorkedBefore", "Contact imported");
                          }
                        else if (record.contact)
                          {
                            ++result.rejected_records;
                            outcome = QCoreApplication::translate ("WorkedBefore", "Contact skipped: CALL is unavailable");
                            if (!record.warning_count)
                              diagnose (buffer.indexOf ('<', buffer_start), "CALL", QCoreApplication::translate ("WorkedBefore", "Missing or empty CALL"), {}, outcome);
                          }
                      }
                    for (auto const& issue : record.issues)
                      diagnose (buffer_start + issue.position, issue.field, issue.reason, issue.descriptor, outcome, call);
                    result.diagnostic_count += record.warning_count - record.issues.size ();
                    initial = false;
                    buffer_start = record_end;
                    cursor = {};
                    cursor.position = buffer_start;
                    if (buffer_start >= read_chunk_size)
                      {
                        discard (buffer_start);
                        buffer_start = 0;
                        cursor.position = 0;
                      }
                  }
                if ((!data && inputFile.error () != QFile::NoError) || in.status () == QTextStream::ReadCorruptData)
                  {
                    throw LoaderException (std::runtime_error {QCoreApplication::translate ("WorkedBefore", "Error reading ADIF file: %1").arg (device->errorString ()).toLocal8Bit ()});
                  }
              }
          }
        else
          {
            throw LoaderException (std::runtime_error {QCoreApplication::translate ("WorkedBefore", "Error opening ADIF file: %1").arg (device->errorString ()).toLocal8Bit ()});
          }
      }
    catch (LoaderException const& e)
      {
        result.error = e.error ();
        result.stopped = true;
        result.status = worked.empty () ? source_status::Failed : source_status::Incomplete;
      }

    if (result.diagnostic_count)
      {
        QStringList details;
        details.append (QCoreApplication::translate ("WorkedBefore", "%1 records imported; %2 partially imported; %3 records skipped; %4 unfinished tails. %5")
                        .arg (result.imported_records).arg (result.partial_records).arg (result.rejected_records).arg (result.unfinished_tails)
                        .arg (result.stopped ? QCoreApplication::translate ("WorkedBefore", "Scan stopped early.")
                                            : QCoreApplication::translate ("WorkedBefore", "Scan reached end of file.")));
        for (auto const& diagnostic : result.diagnostics)
          details.append (QCoreApplication::translate ("WorkedBefore", "Line %1: %2%3. %4 %5 %6")
                          .arg (QString::number (diagnostic.line), diagnostic.reason,
                                diagnostic.field.isEmpty () ? QString {} : ": " + diagnostic.field,
                                diagnostic.descriptor, diagnostic.outcome, diagnostic.call.isEmpty () ? QString {} : "CALL: " + diagnostic.call));
        if (result.diagnostic_count > static_cast<quint64> (result.diagnostics.size ()))
          details.append (QCoreApplication::translate ("WorkedBefore", "%1 additional diagnostics omitted.")
                          .arg (result.diagnostic_count - result.diagnostics.size ()));
        if (!result.error.isEmpty ()) details.append (result.error);
        result.error = details.join ('\n');
        if (result.status == source_status::Complete) result.status = source_status::Warnings;
      }
    check_load_cancelled (stop, "file_complete");
    parse.finish (QString {"unique_entries=%1"}.arg (worked.size ()));
    return result;
  }

  constexpr int anchor_size {64};

  // What a source file looked like when it was last read or written by us.
  struct file_signature
  {
    bool exists {false};
    qint64 size {0};
    qint64 modified {0};
    // Last bytes of the file, used to recognise that it only grew by appending.
    QByteArray anchor;
    bool operator== (file_signature const& other) const
    {
      return exists == other.exists && size == other.size && modified == other.modified;
    }
  };

  file_signature signature_of (QString const& path, bool with_anchor = false)
  {
    QFileInfo info {path};
    info.refresh ();
    file_signature signature {info.exists (), info.size (), info.lastModified ().toMSecsSinceEpoch (), {}};
    if (with_anchor && signature.exists && signature.size > 0)
      {
        QFile file {path};
        auto const length = qMin<qint64> (anchor_size, signature.size);
        if (file.open (QIODevice::ReadOnly) && file.seek (signature.size - length))
          signature.anchor = file.read (length);
      }
    return signature;
  }

  struct load_result
  {
    worked_before_database_type worked;
    QHash<QString, file_signature> signatures; // baseline for the change check
    QStringList errors;
    QStringList folder_summaries;
    int directory_failures {0};
    int files_read {0};
    int files_incomplete {0};
    quint64 warnings {0};
    quint64 partial_records {0};
    quint64 rejected_records {0};
    quint64 imported_records {0};   // IC8TEM-Claude (4/12, T1 misura): QSO letti, per la riga "T1 LOG"
    quint64 bytes_read {0};         // IC8TEM-Claude (4/12, T1 misura): byte dei file letti, cartelle comprese
    int files_failed {0};
    int files_expected {0};
    bool primary_absent {false};
    bool cancelled {false};
    bool failed {false};   // IC8TEM-Claude (22/12, voce 551): lettura caduta (memoria), restano i QSO di prima
  };

  // IC8TEM-Claude T1 (4/12): il caricamento in background restituisce un puntatore
  // condiviso invece del load_result per valore. Con Qt5 QFuture<T> tiene una copia
  // del risultato nel proprio archivio (e RunFunctionTask un'altra) e result () ne
  // restituisce una terza: con un log grande erano ~30-35 MB in piu' tenuti per tutta
  // la sessione (fino al caricamento successivo) e un picco di ~3x a fine caricamento.
  // Ora si copia solo il puntatore e il database passa a worked_ con uno swap.
  using load_handle = std::shared_ptr<load_result>;

  QString history_path_key (QString path)
  {
#ifdef Q_OS_WIN
    path = path.toCaseFolded ();
#endif
    return path;
  }

  QStringList discover_folder (HistoryFolder const& folder, load_result& result, std::atomic_bool const& stop)
  {
    QStringList matches;
    QStringList directories {folder.path};
    QStringList errors;
    while (!directories.isEmpty ())
      {
        check_load_cancelled (stop, "directory");
        auto path = directories.takeLast ();
        QFileInfo info {path};
        if (path != folder.path && info.isSymLink ()) continue;
        QString error;
        if (!info.exists ()) error = QCoreApplication::translate ("WorkedBefore", "Folder does not exist");
        else if (!info.isDir ()) error = QCoreApplication::translate ("WorkedBefore", "Not a folder");
        else if (!info.isReadable () || !QDir {path}.isReadable ()
#ifndef Q_OS_WIN
                 || !info.isExecutable ()
#endif
                 ) error = QCoreApplication::translate ("WorkedBefore", "Folder cannot be read or searched");
        if (!error.isEmpty ())
          {
            errors.append (QDir::toNativeSeparators (path) + ": " + error);
            continue;
          }

        // Qt cannot report every enumeration failure or provide an atomic snapshot;
        // check accessibility before traversal so known failures are not reported as empty folders.
        QDirIterator entries {path, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot};
        QStringList children;
        while (entries.hasNext ())
          {
            check_load_cancelled (stop, "directory_entry");
            entries.next ();
            check_load_cancelled (stop, "directory_entry_ready");
            auto const entry = entries.fileInfo ();
            if (entry.isDir ())
              {
                if (folder.include_subfolders && !entry.isSymLink ())
                  children.append (entry.absoluteFilePath ());
              }
            else if (entry.isFile ()
                     && (entry.suffix ().compare ("adi", Qt::CaseInsensitive) == 0
                         || entry.suffix ().compare ("adif", Qt::CaseInsensitive) == 0))
              matches.append (entry.absoluteFilePath ());
          }
        check_load_cancelled (stop, "directory_sort");
        children.sort ();
        check_load_cancelled (stop, "directory_sort_complete");
        for (auto it = children.crbegin (); it != children.crend (); ++it)
          {
            check_load_cancelled (stop, "directory_queue");
            directories.append (*it);
          }
      }
    check_load_cancelled (stop, "folder_sort");
    matches.sort ();
    check_load_cancelled (stop, "folder_sort_complete");
    auto summary = QCoreApplication::translate ("WorkedBefore", "Folder — %1 — %2 — %3 matching files")
      .arg (QDir::toNativeSeparators (folder.path))
      .arg (folder.include_subfolders
            ? QCoreApplication::translate ("WorkedBefore", "Includes subfolders")
            : QCoreApplication::translate ("WorkedBefore", "This folder only"))
      .arg (matches.size ());
    if (!errors.isEmpty ())
      summary += QCoreApplication::translate ("WorkedBefore", "; discovery incomplete (%1 directory failures)").arg (errors.size ());
    result.folder_summaries.append (summary);
    result.directory_failures += errors.size ();
    result.errors.append (errors);
    return matches;
  }

  load_result load_sources (QString const& primary, QStringList const& supplemental, HistoryFolders const& folders,
                            AD1CCty const * prefixes, PerformanceTrace::RunId run, std::atomic_bool const& stop)
  {
    try
      {
        check_load_cancelled (stop, "load_start");
        load_result result;
        auto configured = WorkedBefore::normalize_history_files (supplemental, primary);
        check_load_cancelled (stop, "sources_normalized");
        configured.prepend (primary);
        QStringList discovered;
        for (auto const& folder : folders)
          {
            check_load_cancelled (stop, "folder");
            discovered.append (discover_folder (folder, result, stop));
          }
        check_load_cancelled (stop, "sources_sort");
        discovered.sort ();
        check_load_cancelled (stop, "sources_sort_complete");
        configured.append (discovered);
        QStringList sources;
        QSet<QString> seen;
        for (auto const& path : configured)
          {
            check_load_cancelled (stop, "canonical_path");
            auto canonical = QFileInfo {path}.canonicalFilePath ();
            auto key = history_path_key (canonical.isEmpty () ? path : canonical);
            if (!seen.contains (key))
              {
                seen.insert (key);
                sources.append (path);
              }
          }
        result.files_expected = sources.size ();
        for (auto const& path : sources)
          {
            check_load_cancelled (stop, "source");
            if (path == primary && !QFileInfo::exists (path) && !QFileInfo {path}.isSymLink ())
              {
                result.primary_absent = true;
                --result.files_expected;
                continue;
              }
            auto source = loader (path, prefixes, run, stop);
            bool recovered = source.status == source_status::Incomplete;
            result.warnings += source.diagnostic_count;
            result.partial_records += source.partial_records;
            result.rejected_records += source.rejected_records;
            result.imported_records += source.imported_records;   // IC8TEM-Claude (4/12, T1 misura)
            if (source.status != source_status::Failed)
              {
                if (result.worked.empty ()) result.worked.swap (source.worked);
                else
                  {
                    unsigned merged {0};
                    for (auto const& entry : source.worked)
                      {
                        if (!(merged++ % 256)) check_load_cancelled (stop, "merge");
                        insert_worked (result.worked, entry);
                      }
                  }
                if (recovered) ++result.files_incomplete;
                else ++result.files_read;
                // IC8TEM-Claude (4/12, T1 misura): conta anche i file trovati nelle cartelle aggiuntive, che non
                // stanno nei segnali; uno stat per file, nel thread del caricatore
                result.bytes_read += static_cast<quint64> (QFileInfo {path}.size ());
              }
            else
              {
                ++result.files_failed;
              }
            if (!source.error.isEmpty ())
              result.errors.append (QDir::toNativeSeparators (path) + ": " + source.error);
          }
        check_load_cancelled (stop, "load_complete");
        return result;
      }
    catch (LoadCancelled const&)
      {
        load_result result;
        result.cancelled = true;
        return result;
      }
  }
}

namespace
{
  struct poll_result
  {
    enum class action {None, Reload, Append} what {action::None};
    QString primary;
    file_signature known;   // primary log signature this result is based on
    file_signature current; // primary log signature after the appended bytes
    QByteArray appended;
  };

  constexpr qint64 max_append_bytes {256 * 1024};

  bool ends_at_record_boundary (QByteArray const& bytes)
  {
    auto const end = bytes.trimmed ().toLower ();
    return end.endsWith ("<eor>") || end.endsWith ("<eoh>");
  }

  // Decide whether anything changed since 'known'. When only the primary log grew
  // and the bytes before the growth are the ones we saw, return the appended bytes.
  // Runs on a worker thread and touches only files, never shared state.
  poll_result check_sources (QStringList const& paths, QHash<QString, file_signature> const& known)
  {
    poll_result result;
    QStringList changed;
    for (auto const& path : paths)
      {
        auto const old = known.constFind (path);
        if (old == known.constEnd () || !(*old == signature_of (path))) changed.append (path);
      }
    if (changed.isEmpty ()) return result;
    result.what = poll_result::action::Reload;
    auto const primary = paths.first ();
    result.primary = primary;
    auto const old = known.constFind (primary);
    if (changed.size () != 1 || changed.first () != primary || old == known.constEnd ()
        || !old->exists || old->size <= 0 || !ends_at_record_boundary (old->anchor)) return result;
    result.known = *old;
    auto const current = signature_of (primary);
    if (!current.exists || current.size <= old->size) return result;
    // A large addition is parsed more cheaply, and off the GUI thread, by a full reload.
    if (current.size - old->size > max_append_bytes) return result;
    QFile file {primary};
    auto const start = old->size - old->anchor.size ();
    if (!file.open (QIODevice::ReadOnly) || !file.seek (start)) return result;
    auto const data = file.read (current.size - start);
    if (data.size () != current.size - start || !data.startsWith (old->anchor)) return result;
    result.appended = data.mid (old->anchor.size ());
    if (!ends_at_record_boundary (result.appended))
      {
        // Another program is partway through a record: look again at the next check.
        result.what = poll_result::action::None;
        return result;
      }
    result.current = current;
    result.current.anchor = data.right (anchor_size);
    result.what = poll_result::action::Append;
    return result;
  }
}

class WorkedBefore::impl final
{
public:
  impl (Configuration const * configuration)
    : construction_trace_ {"logbook.construct"}
    , configuration_ {configuration}
    , path_ {configuration->adif_log_file_path ()}
    , prefixes_ {configuration}
  {
    construction_trace_.finish ();
  }

  bool stopping () const {return stop_requested_.load (std::memory_order_relaxed);}

  void request_stop ()
  {
    stop_requested_.store (true, std::memory_order_relaxed);
#ifdef WSJT_WORKED_BEFORE_LOAD_CHECKPOINT
    WSJT_WORKED_BEFORE_LOAD_CHECKPOINT ("stop_requested", stop_requested_);
#endif
  }

  QStringList watched_paths () const
  {
    // A history file that is the same file as the log (a link, another spelling) must
    // not be watched on its own: our own appends would then look like foreign changes.
    auto key = [] (QString const& path) {
      auto const canonical = QFileInfo {path}.canonicalFilePath ();
      return canonical.isEmpty () ? QDir::cleanPath (path) : canonical;
    };
    QStringList paths {path_};
    QStringList keys {key (path_)};
    for (auto const& file : configuration_->supplemental_history_files ())
      {
        auto const k = key (file);
        if (keys.contains (k, Qt::CaseSensitive)) continue;
        keys.append (k);
        paths.append (file);
      }
    return paths;
  }

  // Look for changes to the log and history files on a worker thread: a file
  // on an unreachable network drive must not stall the GUI every few seconds.
  void start_poll ()
  {
    poll_pending_ = true;
    poll_future_ = QtConcurrent::run ([paths = watched_paths (), known = watched_] {
        return check_sources (paths, known);
      });
    poll_watcher_.setFuture (poll_future_);
  }

  void start_loader ()
  {
    if (stopping ()) return;
    loader_run_ = PerformanceTrace::current_run ();
    {
      PerformanceTrace::Phase prefixes_reload {loader_run_, "logbook.prefixes_reload"};
      prefixes_.reload (configuration_);
    }
    PerformanceTrace::milestone (loader_run_, "logbook.load_started");
    t1_load_timer_.start ();   // IC8TEM-Claude (4/12, T1 misura)
    async_loader_ = QtConcurrent::run ([primary = path_, files = configuration_->supplemental_history_files (),
                                       folders = configuration_->supplemental_history_folders (), prefixes = &prefixes_,
                                       run = loader_run_, stop = &stop_requested_] {
        // IC8TEM-Claude (22/12, voce 551, seconda revisione): un'eccezione qui (std::bad_alloc: log grande e memoria
        // presa da altri programmi) usciva da result () nello slot della finestra e chiudeva NBMODES. Ora la lettura
        // risulta caduta: handle_loader_finished tiene i QSO di prima e riprova piu' tardi
        load_handle result;
        try
          {
            // Baseline for the change check, taken before anything is read so that a
            // write made during the load is noticed afterwards.
            QHash<QString, file_signature> signatures;
            signatures.insert (primary, signature_of (primary, true));
            for (auto const& file : files) signatures.insert (file, signature_of (file));
            // IC8TEM-Claude T1 (4/12): il load_result viene spostato (non copiato) in un
            // oggetto condiviso; il futuro conserva solo il puntatore (vedi load_handle)
            result = std::make_shared<load_result> (load_sources (primary, files, folders, prefixes, run, *stop));
            result->signatures = signatures;
          }
        catch (...)
          {
            result = std::make_shared<load_result> ();
            result->failed = true;
          }
        return result;
      });
    loader_watcher_.setFuture (async_loader_);
  }

  PerformanceTrace::Phase construction_trace_;
  Configuration const * configuration_;
  QString path_;
  QHash<QString, file_signature> watched_;
  QTimer * poll_timer_ {nullptr};
  QFutureWatcher<poll_result> poll_watcher_;
  QFuture<poll_result> poll_future_;
  bool poll_pending_ {false};
  AD1CCty prefixes_;
  // IC8TEM-Claude T1 (4/12): futuro con puntatore condiviso, non con il load_result intero
  QFutureWatcher<load_handle> loader_watcher_;
  QFuture<load_handle> async_loader_;
  std::atomic_bool stop_requested_ {false};
  worked_before_database_type worked_;
  // NBMODES: stati gia' lavorati (dal locatore, tabella di JTDX), ricostruiti quando il log cambia
  mutable QHash<QString, QSet<QString>> state_cache_;
  mutable std::size_t state_cache_size_ {std::size_t (-1)};
  worked_before_database_type added_during_load_;
  QString load_status_;
  QString load_errors_;
  WorkedBeforeLoadState load_state_;
  PerformanceTrace::RunId loader_run_ {0};
  // IC8TEM-Claude (22/12, voce 551): letture cadute di fila per la memoria e nuovo tentativo in attesa (intanto il controllo
  // ogni 2 s tace); aggiunta in coda interrotta a meta'; log a cui appartengono i QSO in uso (vuoto = nessuno)
  int failed_loads_ {0};
  QTimer retry_timer_;
  bool tail_failed_ {false};
  QString worked_path_;
  // IC8TEM-Claude (4/12, T1 misura): durata e motivo dell'ultima ricarica completa, per la riga "T1 LOG"
  QElapsedTimer t1_load_timer_;
  QString t1_reload_reason_;
};

WorkedBefore::WorkedBefore (Configuration const * configuration)
  : m_ {configuration}
{
  Q_ASSERT (configuration);
  connect (&m_->loader_watcher_, &QFutureWatcher<load_handle>::finished, // IC8TEM-Claude T1 (4/12): tipo del futuro
           this, &WorkedBefore::handle_loader_finished);
  connect (configuration, &Configuration::supplemental_history_sources_changed, this, &WorkedBefore::reload);
  connect (QCoreApplication::instance (), &QCoreApplication::aboutToQuit, this, [this] {m_->request_stop ();});
  // voce 551, terza revisione: un timer solo, che reload () ferma: prima ogni lettura caduta ne lasciava uno in corsa
  m_->retry_timer_.setSingleShot (true);
  connect (&m_->retry_timer_, &QTimer::timeout, this, [this] {
      m_->t1_reload_reason_ = "nuovo tentativo dopo una lettura caduta per la memoria";
      reload ();
    });
  m_->poll_timer_ = new QTimer {this};
  connect (m_->poll_timer_, &QTimer::timeout, this, [this] {
      // A running load snapshots the sources when it starts, so changes made
      // meanwhile are noticed by the first check after it completes.
      if (m_->stopping () || m_->load_state_.active () || m_->poll_pending_) return;
      if (m_->retry_timer_.isActive ()) return;   // voce 551: se no una lettura caduta ripartirebbe ogni 2 s
      if (m_->tail_failed_)
        {
          m_->t1_reload_reason_ = "aggiunta in coda interrotta dalla memoria";
          reload ();
          return;
        }
      m_->start_poll ();
    });
  connect (&m_->poll_watcher_, &QFutureWatcher<poll_result>::finished, this, [this] {
      m_->poll_pending_ = false;
      if (m_->stopping () || m_->load_state_.active ()) return;
      auto const result = nbm::safeResult (m_->poll_watcher_, poll_result {}, "Controllo del log");   // voce 551
      if (poll_result::action::Reload == result.what)
        {
          // IC8TEM-Claude (4/12, T1 misura)
          m_->t1_reload_reason_ = "file cambiato non solo in coda, o aggiunta oltre 256 kB";
          reload ();
        }
      else if (poll_result::action::Append == result.what)
        {
          // Ignore the result if our own logging or a reload moved the baseline meanwhile;
          // the next check starts again from the current state.
          auto const known = m_->watched_.find (m_->path_);
          if (result.primary != m_->path_ || known == m_->watched_.end () || !(*known == result.known)) return;
          try
            {
              QElapsedTimer t1_timer;   // IC8TEM-Claude (4/12, T1 misura)
              t1_timer.start ();
              auto parsed = loader (m_->path_, &m_->prefixes_, m_->loader_run_, m_->stop_requested_, &result.appended, true);
              if (parsed.unfinished_tails) return;
              if (parsed.status != source_status::Complete)
                {
                  m_->t1_reload_reason_ = "aggiunta in coda non leggibile";   // IC8TEM-Claude (4/12, T1 misura)
                  reload ();
                  return;
                }
              for (auto const& entry : parsed.worked)
                {
                  check_load_cancelled (m_->stop_requested_, "append");
                  insert_worked (m_->worked_, entry);
                }
              *known = result.current;
              // IC8TEM-Claude (4/12, T1 misura): via veloce, senza rileggere tutto il log
              LOG_INFO ("T1 LOG: via incrementale, " << parsed.imported_records << " QSO da " << result.appended.size ()
                        << " byte aggiunti in coda al log in " << t1_timer.elapsed () << " ms, totale " << m_->worked_.size () << " voci");
            }
          catch (LoadCancelled const&)
            {
            }
          catch (...)
            {
              // IC8TEM-Claude (22/12, voce 551): memoria finita. Terza revisione: una parte dei QSO puo' essere gia'
              // entrata, e il controllo dopo li rimetteva tutti (conteggi doppi). Si rilegge il log intero, al prossimo
              // controllo: qui la memoria manca adesso
              m_->tail_failed_ = true;
              LOG_WARN ("Registro: aggiunta in coda non letta, memoria non sufficiente");
            }
        }
    });
  set_source_poll_interval (2000);
  m_->t1_reload_reason_ = "avvio";   // IC8TEM-Claude (4/12, T1 misura)
  reload ();
}

void WorkedBefore::set_source_poll_interval (int milliseconds)
{
  if (milliseconds > 0) m_->poll_timer_->start (milliseconds);
  else m_->poll_timer_->stop ();
}

void WorkedBefore::handle_loader_finished ()
{
  if (m_->stopping ()) return;
  m_->load_state_.begin_completion ();
  if (m_->load_state_.reload_pending ())
    {
      m_->load_state_.finish_completion ();
      m_->start_loader ();
      return;
    }
  // IC8TEM-Claude T1 (4/12): si prende solo il puntatore dal futuro (nessuna copia del
  // database); 'result' e' un riferimento all'oggetto condiviso, il resto e' invariato
  load_handle loaded;
  try
    {
      loaded = m_->loader_watcher_.result ();
    }
  catch (LoaderException const& e)
    {
      loaded = std::make_shared<load_result> ();
      loaded->errors.append (e.error ());
    }
  catch (...)   // voce 551
    {
      loaded = std::make_shared<load_result> ();
      loaded->failed = true;
    }
  if (!loaded) loaded = std::make_shared<load_result> ();
  load_result& result = *loaded;
  if (result.cancelled) return;
  int retry_minutes {0};
  if (result.failed)
    {
      // IC8TEM-Claude (22/12, voce 551, seconda revisione): restano in uso i QSO gia' letti (e quelli messi a log intanto,
      // che add () mette anche li'). Si riprova dopo 1, 5 e poi ogni 15 minuti: rileggere tutto il log subito, con la
      // memoria ancora piena, cadrebbe di nuovo
      static constexpr int minutes[] {1, 5, 15};
      retry_minutes = minutes[std::min (m_->failed_loads_, 2)];
      ++m_->failed_loads_;
      m_->retry_timer_.start (retry_minutes * 60 * 1000);
      if (m_->worked_path_ == m_->path_)
        result.errors.append (tr ("Not enough memory to read the log: the contacts already loaded stay in use, new attempt in %1 min.").arg (retry_minutes));
      else
        {
          // terza revisione: log cambiato o cancellato: i QSO in uso sono di quello di prima e non valgono piu' (e tengono
          // memoria). Restano solo quelli messi a log dopo
          worked_before_database_type {}.swap (m_->worked_);
          for (auto const& entry : m_->added_during_load_) insert_worked (m_->worked_, entry);
          m_->worked_path_ = m_->path_;
          result.errors.append (tr ("Not enough memory to read the log: new attempt in %1 min.").arg (retry_minutes));
        }
    }
  else
    {
      m_->failed_loads_ = 0;
      for (auto const& entry : m_->added_during_load_) insert_worked (result.worked, entry);
      m_->watched_ = result.signatures;
      m_->worked_.swap (result.worked);
      m_->worked_path_ = m_->path_;
    }
  m_->state_cache_size_ = std::size_t (-1);   // IC8TEM-Claude (9/12, voce 56): log riletto (filtro cambiato), stati da rifare
  // IC8TEM-Claude T1 (4/12): dopo lo swap result.worked contiene il database precedente;
  // l'oggetto e' condiviso con l'archivio del futuro, che vive fino al prossimo
  // caricamento, quindi lo si libera subito qui (prima era liberato a fine funzione)
  worked_before_database_type {}.swap (result.worked);
  auto n = m_->worked_.size ();
  if (result.failed)   // voce 551, terza revisione: «caricati 0 QSO da 0 file» diceva un'altra cosa
    LOG_WARN ("T1 LOG: lettura caduta per la memoria dopo " << m_->t1_load_timer_.elapsed () << " ms, in uso " << n
              << " voci, nuovo tentativo fra " << retry_minutes << " minuti");
  else
  {
    // IC8TEM-Claude (4/12, T1 misura): una riga per ogni ricarica completa (dimensioni prese dal caricatore,
    // nessun accesso al disco qui); il totale comprende i file delle cartelle aggiuntive
    double const total_mb = result.bytes_read / 1048576.0;
    LOG_INFO ("T1 LOG: via completa, caricati " << result.imported_records << " QSO (" << n << " voci) da " << result.files_read << " file (log "
              << QString::number (result.signatures.value (m_->path_).size / 1048576.0, 'f', 1) << " MB, totale "
              << QString::number (total_mb, 'f', 1) << " MB) in " << m_->t1_load_timer_.elapsed () << " ms, motivo: "
              << (m_->t1_reload_reason_.isEmpty () ? QString {"impostazioni o richiesta del programma"} : m_->t1_reload_reason_));
  }
  m_->t1_reload_reason_.clear ();
  m_->load_errors_ = result.errors.join ('\n');
  if (result.failed)
    {
      m_->load_status_ = result.errors.last ();   // voce 551
    }
  else if (result.errors.isEmpty ())
    {
      m_->load_status_ = tr ("History loaded: %1 unique worked-before entries; %2 files loaded.").arg (n).arg (result.files_read);
    }
  else if (result.files_read && !result.files_incomplete && !result.files_failed && !result.directory_failures)
    {
      m_->load_status_ = tr ("History loaded with warnings: %1 warnings; %2 contacts skipped; %3 partially imported; %4 unique worked-before entries.")
        .arg (result.warnings).arg (result.rejected_records).arg (result.partial_records).arg (n);
    }
  else if (result.files_read || result.files_incomplete)
    {
      m_->load_status_ = tr ("Incomplete history: %1 unique worked-before entries; %2 of %3 files loaded completely; %4 incomplete; %5 failed.")
        .arg (n).arg (result.files_read).arg (result.files_expected).arg (result.files_incomplete).arg (result.files_failed);
    }
  else
    {
      m_->load_status_ = tr ("History load failed: %1 unique worked-before entries; no files loaded; %2 failed.")
        .arg (n).arg (result.files_failed);
    }
  if (result.primary_absent)
    {
      m_->load_status_ += tr (" The primary log was absent when scanned.");
    }
  if (result.directory_failures)
    m_->load_status_ += tr (" Directory discovery failures: %1.").arg (result.directory_failures);
  if (!result.folder_summaries.isEmpty ())
    {
      m_->load_status_ += "\n\n" + result.folder_summaries.join ('\n');
      m_->load_status_ += "\n" + tr ("Folder matches may overlap; the overall loaded count represents unique files.");
    }
  QString cty_ver = m_->prefixes_.version();
  auto const error = m_->load_errors_;
  LOG_DEBUG(QString{"WorkedBefore::reload: CTY.DAT version %1"}.arg (cty_ver));
  QPointer<WorkedBefore> guard {this};
  Q_EMIT finished_loading (n, cty_ver, error);
  if (!guard || m_->stopping ())
    {
      return;
    }
  if (WorkedBeforeLoadState::CompletionResult::Restart == m_->load_state_.finish_completion ())
    {
      m_->load_status_ = tr ("Loading history… Previous results remain in use until loading completes.");
      m_->start_loader ();
      Q_EMIT loading_started ();
    }
  else
    {
      m_->added_during_load_.clear ();
    }
}

QString WorkedBefore::cty_version () const
{
  return m_->prefixes_.version ();
}

void WorkedBefore::reload ()
{
  if (m_->stopping ()) return;
  auto const path = m_->configuration_->adif_log_file_path ();
  if (path != m_->path_)
    {
      m_->path_ = path;
      m_->added_during_load_.clear ();
    }
  m_->retry_timer_.stop ();   // voce 551
  m_->tail_failed_ = false;
  auto action = m_->load_state_.request_reload ();
  m_->load_status_ = tr ("Loading history… Previous results remain in use until loading completes.");
  m_->load_errors_.clear ();
  if (WorkedBeforeLoadState::ReloadResult::Start == action)
    {
      m_->added_during_load_.clear ();
      m_->start_loader ();
    }
  Q_EMIT loading_started ();
}

WorkedBefore::~WorkedBefore ()
{
  PerformanceTrace::Phase shutdown_wait {"logbook.shutdown_wait"};
  m_->request_stop ();
  disconnect (&m_->loader_watcher_, nullptr, this, nullptr);
  disconnect (&m_->poll_watcher_, nullptr, this, nullptr);
  // The load worker borrows the prefix database and stop flag until it has exited.
  // The poll worker only works on copies, so a poll stuck on an unreachable drive is left to finish.
  nbm::safeWait (m_->async_loader_, "Lettura del log");   // voce 551: un distruttore non deve rilanciare l'errore
}

QString const& WorkedBefore::path () const
{
  return m_->path_;
}

QString const& WorkedBefore::load_status () const
{
  return m_->load_status_;
}

QString const& WorkedBefore::load_errors () const
{
  return m_->load_errors_;
}

QStringList WorkedBefore::normalize_history_files (QStringList const& files, QString const& primary_path)
{
  QStringList result;
  QStringList seen {history_path_key (QDir::cleanPath (QFileInfo {primary_path}.absoluteFilePath ()))};
  for (auto const& path : files)
    {
      if (path.isEmpty ()) continue;
      auto absolute = QDir::cleanPath (QFileInfo {path}.absoluteFilePath ());
      auto key = history_path_key (absolute);
      if (!seen.contains (key))
        {
          seen.append (key);
          result.append (absolute);
        }
    }
  return result;
}

HistoryFolders WorkedBefore::normalize_history_folders (HistoryFolders const& folders)
{
  HistoryFolders result;
  QSet<QString> seen;
  for (auto const& folder : folders)
    {
      if (folder.path.isEmpty ()) continue;
      auto absolute = QDir::cleanPath (QFileInfo {folder.path}.absoluteFilePath ());
      auto key = history_path_key (absolute);
      if (!seen.contains (key))
        {
          seen.insert (key);
          result.append ({absolute, folder.include_subfolders});
        }
    }
  return result;
}

AD1CCty const * WorkedBefore::countries () const
{
  return &m_->prefixes_;
}

bool WorkedBefore::erase_log ()
{
  QLockFile lock {m_->path_ + ".lock"};
  lock.setStaleLockTime (30000);
  if (!lock.tryLock (2000))
    {
      LOG_WARN ("Could not lock ADIF log file to erase it: " << m_->path_);
    }
  bool const erased = !QFile::exists (m_->path_) || QFile::remove (m_->path_);
  if (!erased) LOG_ERROR ("Could not erase ADIF log file: " << m_->path_);
  lock.unlock ();
  if (erased)
    {
      m_->added_during_load_.clear ();
      m_->worked_path_.clear ();   // voce 551: i QSO in uso non sono piu' di questo log
    }
  m_->t1_reload_reason_ = "log cancellato";   // IC8TEM-Claude (4/12, T1 misura)
  reload ();
  return erased;
}

bool WorkedBefore::add (QString const& call
                        , QString const& grid
                        , QString const& band
                        , QString const& mode
                        , QByteArray const& ADIF_record)
{
  if (call.size ())
    {
      auto const& entity = m_->prefixes_.lookup (call);
      QFile file {m_->path_};
      ensure_parent_directory (file.fileName ());
      // Other WSJT-X instances may share this file. Appends are serialised
      // between instances that use the lock; the record is written in one call.
      QLockFile lock {m_->path_ + ".lock"};
      lock.setStaleLockTime (30000);
      if (!lock.tryLock (2000))
        {
          LOG_WARN ("Could not lock ADIF log file, appending anyway: " << m_->path_);
        }
      if (!file.open(QIODevice::WriteOnly | QIODevice::Append))
        {
          LOG_ERROR ("Error opening ADIF log file for append: " << file.fileName ()
                     << " - " << file.errorString ());
          return false;
        }
      else
        {
          auto const size_at_open = file.size ();
          QByteArray bytes;
          QTextStream out {&bytes};
          if (!size_at_open)
            {
              auto ts = QDateTime::currentDateTimeUtc ().toString ("yyyyMMdd HHmmss");
              auto ver = version (true);
              out <<            // new file
                QString {
                  "ADIF Export\n"
                  "<adif_ver:5>3.1.8\n"
                  "<created_timestamp:15>%0\n"
                  "<programid:6>WSJT-X\n"
                  "<programversion:%1>%2\n"
                  "<eoh>"
                    }.arg (ts).arg (ver.size ()).arg (ver)
                  <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl
#else
                 Qt::endl
#endif
                 ;
            }
          out << ADIF_record << " <eor>" <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl
#else
                 Qt::endl
#endif
                 ;
          out.flush ();
#ifdef Q_OS_WIN
          bytes.replace ("\n", "\r\n");
#endif
          file.seek (file.size ()); // on Windows Qt's append mode is fixed when the file is opened, so another writer may have extended it since
          if (file.write (bytes) != bytes.size () || !file.flush ())
            {
              LOG_ERROR ("Error writing ADIF log file: " << file.fileName ()
                         << " - " << file.errorString ());
              // Do not leave half a record for the next one, unless another writer may have appended.
              if (lock.isLocked ()) file.resize (size_at_open);
              return false;
            }
          file.close ();
          // Our own append must not look like a change made by someone else, unless
          // another writer also appended since the last read. Judge that from the
          // size seen on the open file, not from possibly cached directory metadata.
          auto const known = m_->watched_.find (m_->path_);
          if (known != m_->watched_.end () && known->size == size_at_open && (known->exists || !size_at_open))
            {
              auto const after = signature_of (m_->path_);
              known->exists = true;
              known->size = size_at_open + bytes.size ();
              known->modified = after.modified;
              known->anchor = (known->anchor + bytes).right (anchor_size);
            }
        }
      worked_entry entry {call.toUpper (), grid.left (4).toUpper (), band.toUpper (), mode.toUpper ()
                          , entity, adif_record_date (ADIF_record)};
      insert_worked (m_->worked_, entry);
      if (m_->load_state_.active ())
        {
          insert_worked (m_->added_during_load_, entry);
        }
    }
  return true;
}

bool WorkedBefore::country_worked (QString const& country, QString const& mode, QString const& band,
                                   AD1CCty::EntityView view) const
{
  if (country.isEmpty ()) return false;
  // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): un indice solo per vista, banda senza modo con
  // worked_on_band_any_mode
  auto lookup = [&] (auto const& index) {
    if (!mode.isEmpty ())
      {
        if (!band.isEmpty ())
          return index.end () != index.find (std::make_tuple (country, mode.toUpper (), band.toUpper ()));
        return index.end () != index.find (std::make_tuple (country, mode.toUpper ()));
      }
    if (!band.isEmpty ())
      return worked_on_band_any_mode (index, country, band.toUpper ());
    return index.end () != index.find (country);
  };
  return view == AD1CCty::EntityView::WAE
    ? lookup (m_->worked_.get<wae_entity_mode_band> ())
    : lookup (m_->worked_.get<dxcc_entity_mode_band> ());
}

bool WorkedBefore::grid_worked (QString const& grid, QString const& mode, QString const& band) const
{
  auto gridsquare = grid.left (4).toUpper ();
  if (m_->configuration_->highlight_only_fields ())
    {
      // can't use a direct set find operation or a set operation with
      // a (CompatibleKey, CompatibleCompare) concept so we must
      // partially scan the index
      auto range = boost::make_iterator_range (
                                               m_->worked_.get<grid_mode_band> ().lower_bound (gridsquare.left (2))
                                               , m_->worked_.get<grid_mode_band> ().upper_bound (gridsquare.left (2) + "99"));
      for (worked_entry const& worked : range)
        {
          if ((!mode.size () || mode.toUpper () == worked.mode_)
              && (!band.size () || worked.band_ == band.toUpper ()))
            {
              return true;
            }
        }
    }
  else
    {
      if (mode.size ())
        {
          if (band.size ())
            {
              return m_->worked_.get<grid_mode_band> ().end ()
                != m_->worked_.get<grid_mode_band> ().find (std::make_tuple (gridsquare, mode.toUpper (), band.toUpper ()));
            }
          else
            {
              // partial key lookup
              return m_->worked_.get<grid_mode_band> ().end ()
                != m_->worked_.get<grid_mode_band> ().find (std::make_tuple (gridsquare, mode.toUpper ()));
            }
        }
      else
        {
          // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): niente piu' indice locatore+banda
          if (band.size ())
            {
              return worked_on_band_any_mode (m_->worked_.get<grid_mode_band> (), gridsquare, band.toUpper ());
            }
          else
            {
              // partial key lookup
              return m_->worked_.get<grid_mode_band> ().end ()
                != m_->worked_.get<grid_mode_band> ().find (gridsquare);
            }
        }
    }
  return false;
}

bool WorkedBefore::call_worked (QString const& call, QString const& mode, QString const& band) const
{
  if (mode.size ())
    {
      if (band.size ())
        {
          return m_->worked_.get<call_mode_band> ().end ()
            != m_->worked_.get<call_mode_band> ().find (std::make_tuple (call.toUpper (), mode.toUpper (), band.toUpper ()));
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<call_mode_band> ().end ()
            != m_->worked_.get<call_mode_band> ().find (std::make_tuple (call.toUpper (), mode.toUpper ()));
        }
    }
  else
    {
      // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): niente piu' indice nominativo+banda
      if (band.size ())
        {
          return worked_on_band_any_mode (m_->worked_.get<call_mode_band> (), call.toUpper (), band.toUpper ());
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<call_mode_band> ().end ()
            != m_->worked_.get<call_mode_band> ().find (std::make_tuple (call.toUpper ()));
        }
    }
}

bool WorkedBefore::state_worked (QString const& state, QString const& mode, QString const& band) const
{
  if (state.isEmpty ()) return true;   // stato sconosciuto: niente da segnalare
  if (m_->state_cache_size_ != m_->worked_.size ())
    {
      m_->state_cache_.clear ();
      for (worked_entry const& w : m_->worked_)
        {
          if (w.grid_.size () < 4) continue;
          auto const st = m_->prefixes_.findState (w.grid_);
          if (!st.isEmpty ()) m_->state_cache_[st].insert (w.mode_ + '|' + w.band_);
        }
      m_->state_cache_size_ = m_->worked_.size ();
    }
  auto const it = m_->state_cache_.constFind (state);
  if (it == m_->state_cache_.cend ()) return false;
  auto const m = mode.toUpper (), b = band.toUpper ();
  for (auto const& key : *it)
    {
      int const bar = key.indexOf ('|');
      if ((m.isEmpty () || key.left (bar) == m) && (b.isEmpty () || key.mid (bar + 1) == b)) return true;
    }
  return false;
}

bool WorkedBefore::prefix_worked (QString const& prefix, QString const& mode, QStringList const& bands) const
{
  if (prefix.isEmpty ()) return false;
  auto const pfx = prefix.toUpper ();
  auto const md = mode.toUpper ();
  // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): l'indice per nominativo ora e' call_mode_band
  // (sempre ordinato prima per nominativo: stesse voci scorse)
  auto const& index = m_->worked_.get<call_mode_band> ();
  for (auto it = index.lower_bound (std::make_tuple (pfx)); it != index.end () && it->call_.startsWith (pfx); ++it)
    {
      if (!md.isEmpty () && it->mode_ != md) continue;
      if (!bands.isEmpty () && !bands.contains (it->band_, Qt::CaseInsensitive)) continue;
      if (nbm::wpxPrefix (it->call_) == pfx) return true;
    }
  return false;
}

bool WorkedBefore::call_worked_on_days (QString const& call, QString const& mode, QString const& band,
                                        QSet<QDate> const& days) const
{
  if (days.isEmpty ()) return call_worked (call, mode, band);
  auto any_on_days = [&days] (auto const& range) {
    for (auto it = range.first; it != range.second; ++it)
      {
        if (it->worked_on (days)) return true;
      }
    return false;
  };
  if (mode.size ())
    {
      auto const& index = m_->worked_.get<call_mode_band> ();
      return band.size ()
        ? any_on_days (index.equal_range (std::make_tuple (call.toUpper (), mode.toUpper (), band.toUpper ())))
        : any_on_days (index.equal_range (std::make_tuple (call.toUpper (), mode.toUpper ())));
    }
  // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): senza l'indice nominativo+banda si scorrono le
  // voci del nominativo (poche) tenendo quelle della banda chiesta
  auto const& index = m_->worked_.get<call_mode_band> ();
  auto const range = index.equal_range (std::make_tuple (call.toUpper ()));
  if (!band.size ()) return any_on_days (range);
  auto const wanted_band = band.toUpper ();
  for (auto it = range.first; it != range.second; ++it)
    {
      if (it->band_ == wanted_band && it->worked_on (days)) return true;
    }
  return false;
}

int WorkedBefore::calls_worked_on_days (QString const& band, QSet<QDate> const& days) const
{
  auto const wanted_band = band.toUpper ();
  int count {0};
  QString last_counted;
  // Ordered by call first: each call's entries are adjacent.
  for (auto const& entry : m_->worked_.get<call_mode_band> ())
    {
      if (entry.call_ == last_counted) continue;
      if (!wanted_band.isEmpty () && entry.band_ != wanted_band) continue;
      if (!entry.worked_on (days)) continue;
      last_counted = entry.call_;
      ++count;
    }
  return count;
}

bool WorkedBefore::continent_worked (Continent continent, QString const& mode, QString const& band) const
{
  if (mode.size ())
    {
      if (band.size ())
        {
          return m_->worked_.get<continent_mode_band> ().end ()
            != m_->worked_.get<continent_mode_band> ().find (std::make_tuple (continent, mode.toUpper (), band.toUpper ()));
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<continent_mode_band> ().end ()
            != m_->worked_.get<continent_mode_band> ().find (std::make_tuple (continent, mode.toUpper ()));
        }
    }
  else
    {
      // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): un indice solo, continent+modo+banda
      if (band.size ())
        {
          return worked_on_band_any_mode (m_->worked_.get<continent_mode_band> (), continent, band.toUpper ());
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<continent_mode_band> ().end ()
            != m_->worked_.get<continent_mode_band> ().find (continent);
        }
    }
}

bool WorkedBefore::CQ_zone_worked (int CQ_zone, QString const& mode, QString const& band) const
{
  if (mode.size ())
    {
      if (band.size ())
        {
          return m_->worked_.get<CQ_zone_mode_band> ().end ()
            != m_->worked_.get<CQ_zone_mode_band> ().find (std::make_tuple (CQ_zone, mode.toUpper (), band.toUpper ()));
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<CQ_zone_mode_band> ().end ()
            != m_->worked_.get<CQ_zone_mode_band> ().find (std::make_tuple (CQ_zone, mode.toUpper ()));
        }
    }
  else
    {
      // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): un indice solo, CQ_zone+modo+banda
      if (band.size ())
        {
          return worked_on_band_any_mode (m_->worked_.get<CQ_zone_mode_band> (), CQ_zone, band.toUpper ());
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<CQ_zone_mode_band> ().end ()
            != m_->worked_.get<CQ_zone_mode_band> ().find (CQ_zone);
        }
    }
}

bool WorkedBefore::ITU_zone_worked (int ITU_zone, QString const& mode, QString const& band) const
{
  if (mode.size ())
    {
      if (band.size ())
        {
          return m_->worked_.get<ITU_zone_mode_band> ().end ()
            != m_->worked_.get<ITU_zone_mode_band> ().find (std::make_tuple (ITU_zone, mode.toUpper (), band.toUpper ()));
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<ITU_zone_mode_band> ().end ()
            != m_->worked_.get<ITU_zone_mode_band> ().find (std::make_tuple (ITU_zone, mode.toUpper ()));
        }
    }
  else
    {
      // IC8TEM-Claude (12/12, voce 397 D2, IC8TEM: «Meno RAM»): un indice solo, ITU_zone+modo+banda
      if (band.size ())
        {
          return worked_on_band_any_mode (m_->worked_.get<ITU_zone_mode_band> (), ITU_zone, band.toUpper ());
        }
      else
        {
          // partial key lookup
          return m_->worked_.get<ITU_zone_mode_band> ().end ()
            != m_->worked_.get<ITU_zone_mode_band> ().find (ITU_zone);
        }
    }
}

// NBMODES-IC8TEM: conteggi per la finestra «Locatori e DXCC» (come quella di JTDX)
QMap<QString, QVector<int>> WorkedBefore::counts (CountKind kind, QString const& value, int number,
                                                  Continent continent, bool confirmed_only) const
{
  QMap<QString, QVector<int>> out;
  auto const wanted = value.trimmed ().toUpper ();
  for (auto const& e : m_->worked_)
    {
      bool match {false};
      switch (kind)
        {
        case CountKind::Grid: match = !wanted.isEmpty () && e.grid_ == wanted.left (4); break;
        // IC8TEM-Claude (9/12, voce 89): senza una copia in maiuscolo per ogni voce del log (stesso esito per i nomi
        // di cty.dat, tutti ASCII: prova test_nbm_dxcc_alert::countryCompareAsBefore)
        case CountKind::Dxcc: match = !wanted.isEmpty () && QString::compare (e.dxcc_country_, wanted, Qt::CaseInsensitive) == 0; break;
        case CountKind::Call: match = !wanted.isEmpty () && e.call_ == wanted; break;
        case CountKind::CQZone: match = number > 0 && e.CQ_zone_ == number; break;
        case CountKind::ITUZone: match = number > 0 && e.ITU_zone_ == number; break;
        case CountKind::Continent: match = e.continent_ == continent; break;
        }
      if (!match) continue;
      int const n = confirmed_only ? e.confirmed_ : e.qsos_;
      if (!n) continue;
      auto& row = out[e.band_];
      if (row.isEmpty ()) row = QVector<int> (3, 0);
      int const col = e.mode_ == "FT8" ? 0 : e.mode_ == "FT4" ? 1 : 2;
      row[col] += n;
    }
  return out;
}

// NBMODES-IC8TEM: stato del log per la finestra «Locatori e DXCC» (come JTDX): quanti locatori, DXCC,
// nominativi, zone o continenti DIVERSI per banda, divisi in FT8, FT4, altri e tutti i modi.
// Chiave "" = totale su tutte le bande.
QMap<QString, QVector<int>> WorkedBefore::distinct_counts (CountKind kind, bool confirmed_only) const
{
  QMap<QString, QVector<QSet<QString>>> sets;
  for (auto const& e : m_->worked_)
    {
      if (confirmed_only && !e.confirmed_) continue;
      QString key;
      switch (kind)
        {
        case CountKind::Grid: key = e.grid_; break;
        case CountKind::Dxcc: key = e.dxcc_country_; break;
        case CountKind::Call: key = e.call_; break;
        case CountKind::CQZone: key = e.CQ_zone_ > 0 ? QString::number (e.CQ_zone_) : QString {}; break;
        case CountKind::ITUZone: key = e.ITU_zone_ > 0 ? QString::number (e.ITU_zone_) : QString {}; break;
        case CountKind::Continent: key = AD1CCty::continent (e.continent_); break;
        }
      if (key.isEmpty () || key == "--") continue;
      int const col = e.mode_ == "FT8" ? 0 : e.mode_ == "FT4" ? 1 : 2;
      for (auto const& b : {e.band_, QString {}})
        {
          auto& v = sets[b];
          if (v.isEmpty ()) v.resize (4);
          v[col].insert (key);
          v[3].insert (key);
        }
    }
  QMap<QString, QVector<int>> out;
  for (auto it = sets.cbegin (); it != sets.cend (); ++it)
    out[it.key ()] = {it.value ()[0].size (), it.value ()[1].size (), it.value ()[2].size (), it.value ()[3].size ()};
  return out;
}

bool WorkedBefore::has_confirmations () const
{
  for (auto const& e : m_->worked_) if (e.confirmed_) return true;
  return false;
}

QSet<QString> WorkedBefore::confirmed_dxcc () const
{
  QSet<QString> out;
  for (auto const& e : m_->worked_)
    if (e.confirmed_ && !e.dxcc_country_.isEmpty () && e.dxcc_country_ != QLatin1String ("--"))
      out.insert (e.dxcc_country_.toUpper ());
  return out;
}
