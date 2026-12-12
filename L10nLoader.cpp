#include "L10nLoader.hpp"

#include <vector>
#include <memory>

#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include <QRegularExpression>
#include <QDir>

#include "qt_helpers.hpp"
#include "Logger.hpp"

#include "pimpl_impl.hpp"

class L10nLoader::impl final
{
public:
  explicit impl(QApplication * app)
    : app_ {app}
  {
  }

  bool load_translator (QString const& filename
                        , QString const& directory = QString {}
                        , QString const& search_delimiters = QString {}
                        , QString const& suffix = QString {})
  {
    std::unique_ptr<QTranslator> translator {new QTranslator};
    if (translator->load (filename, directory, search_delimiters, suffix))
      {
        install (std::move (translator));
        return true;
      }
    return false;
  }

  bool load_translator (QLocale const& locale, QString const& filename
                        , QString const& prefix = QString {}
                        , QString const& directory = QString {}
                        , QString const& suffix = QString {})
  {
    std::unique_ptr<QTranslator> translator {new QTranslator};
    if (translator->load (locale, filename, prefix, directory, suffix))
      {
        install (std::move (translator));
        return true;
      }
    return false;
  }

  void install (std::unique_ptr<QTranslator> translator)
  {
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
    // IC8TEM-Claude (12/12, voce 390 D3, IC8TEM: «C1 C2 C3 C4 D1 D3»): con l'italiano «wsjtx_it» e la ricerca per
    // lingua trovano lo stesso file, che si installava due volte (risorsa compressa: due copie decompresse, circa
    // 1,1 MB in piu'). Si salta solo se e' lo stesso file dell'ultimo installato: allora non cambia niente nell'ordine.
    if (!translators_.empty () && !translator->filePath ().isEmpty ()
        && translator->filePath () == translators_.back ()->filePath ())
      return;
#endif
    app_->installTranslator (translator.get ());
    translators_.push_back (std::move (translator));
  }
  
  QApplication * app_;
  std::vector<std::unique_ptr<QTranslator>> translators_;
};

L10nLoader::L10nLoader (QApplication * app, QLocale const& locale, QString const& language_override)
  : m_ {app}
{
  LOG_INFO (QString {"locale: language: %1 script: %2 country: %3 ui-languages: %4"}
     .arg (QLocale::languageToString (locale.language ()))
     .arg (QLocale::scriptToString (locale.script ()))
     .arg (QLocale::countryToString (locale.country ()))
     .arg (locale.uiLanguages ().join (", ")));

  // Explicit source English must also bypass local catalogs used by translators.
  if (language_override.contains (QRegularExpression {"^(?:en|en[-_]US)$"}))
    {
      return;
    }

  // System locales retain the OS preference list; explicit choices use one language.
  QLocale const selected_locale {language_override.isEmpty () ? locale : QLocale {language_override}};
  auto const ui_languages = selected_locale.uiLanguages ();
  auto const primary_locale = ui_languages.isEmpty () ? selected_locale : QLocale {ui_languages.front ()};
  auto const base_language = primary_locale.name ().section ('_', 0, 0);
  QString const translations_dir {":/Translations"};

  LOG_INFO (QString {"Selected interface language: %1"}.arg (selected_locale.name ()));
  // IC8TEM-Claude (9/12, voce 45, L2b): arabo, ebraico e urdu si scrivono da destra a sinistra. Qt lo
  // decide da QT_LAYOUT_DIRECTION dei qtbase_*.qm, ma per l'urdu Qt 5.15 non ha qtbase: la direzione
  // si prende dalla lingua scelta e si fissa qui, prima che Qt la ricalcoli al cambio di traduzione.
  // A ogni cambio di traduzione Qt 5.15 rilegge QGuiApplication::tr ("QT_LAYOUT_DIRECTION") e senza
  // «RTL» rimette la finestra da sinistra a destra: un traduttore minimo risponde «RTL» a quella voce.
  if (primary_locale.textDirection () == Qt::RightToLeft)
    {
      struct RtlTranslator final : QTranslator
      {
        QString translate (char const * context, char const * source, char const *, int) const override
        {
          return !qstrcmp (context, "QGuiApplication") && !qstrcmp (source, "QT_LAYOUT_DIRECTION")
            ? QStringLiteral ("RTL") : QString {};
        }
        bool isEmpty () const override {return false;}
      };
      m_->install (std::unique_ptr<QTranslator> {new RtlTranslator});
      app->setLayoutDirection (Qt::RightToLeft);
      LOG_INFO ("Interface laid out right to left");
    }
  if (m_->load_translator (selected_locale, "qt", "_", translations_dir))
    {
      LOG_INFO ("Loaded Qt translations for selected language from resources");
    }

  // Install base catalogs first so regional catalogs can override individual strings.
  m_->load_translator ("wsjtx_" + base_language, translations_dir);
  m_->load_translator (selected_locale, "wsjtx", "_", translations_dir);
  // IC8TEM-Claude (4/12, L2a): Qt mette «pt» prima di «pt-BR» negli uiLanguages di pt_BR, quindi una
  // scelta esplicita come pt_BR caricava solo wsjtx_pt (portoghese europeo). Il catalogo esatto della
  // scelta si installa per ultimo, cosi' vince sugli altri.
  QString exact_override {language_override};
  exact_override.replace ('-', '_');
  bool const regional_override = exact_override.contains ('_');
  if (regional_override)
    {
      m_->load_translator ("wsjtx_" + exact_override, translations_dir);
    }

  // Local catalogs let translators preview only the selected interface language.
  m_->load_translator ("wsjtx_" + base_language);
  m_->load_translator (selected_locale, "wsjtx", "_");
  if (regional_override)
    {
      m_->load_translator ("wsjtx_" + exact_override);
    }
}

L10nLoader::~L10nLoader ()
{
}

QStringList L10nLoader::available_languages ()
{
  QStringList languages {"en"};
  for (auto const& filename : QDir {":/Translations"}.entryList ({"wsjtx_*.qm"}, QDir::Files))
    {
      languages.append (filename.mid (6, filename.size () - 9));
    }
  languages.removeDuplicates ();
  languages.sort ();
  return languages;
}
