// NBMODES-IC8TEM (23/12, voce 750): prepara «decodium-rx-finestra» dai sorgenti di Decodium 4.0 Core Shannon (GPLv3).
// Il decoder (Detector/, lib/) non si tocca: cambia solo utils/decodium_rx.cpp, che passa al decoder gli stessi valori
// della finestra di Decodium (DecodiumBridgeFt8Queue.cpp, DecodiumBridgeFt8Early.cpp, DecodiumBridgeFeedDecoder.cpp).
//   DRX_PASSI  FT8: elenco simboli:profondita:ap:ms, per esempio «41:2:0:2200,47:2:0:2200,50:2:0:4500,50:4:1:-6550»;
//              ms negativo = tempo totale meno quello gia' speso dai passaggi a 50 simboli, saltato sotto 2500 ms
//   DRX_FILI   numero di fili;  DRX_DXCALL / DRX_DXGRID  corrispondente
// Senza queste variabili si comporta come decodium-rx. Uso: node decodium-rx-finestra.js <cartella sorgenti>
const fs = require('fs');
const f = process.argv[2] + '/utils/decodium_rx.cpp';
let s = fs.readFileSync(f, 'utf8');
const crlf = s.includes('\r\n');
s = s.replace(/\r\n/g, '\n');
function cambia (vecchio, nuovo) {
  if (s.split(vecchio).length !== 2) { console.error('non trovato una sola volta: ' + vecchio); process.exit(1); }
  s = s.replace(vecchio, () => nuovo);
}
cambia('    int const threads = std::max (1, std::min (8, static_cast<int> (std::thread::hardware_concurrency ()) / 2));\n',
`    int threads = std::max (1, std::min (8, static_cast<int> (std::thread::hardware_concurrency ()) / 2));
    if (int const fili = qEnvironmentVariableIntValue ("DRX_FILI")) threads = std::max (1, fili);
`);
cambia('    QByteArray const hiscall = fortranField (QString {}, 12);\n',
       '    QByteArray const hiscall = fortranField (qEnvironmentVariable ("DRX_DXCALL"), 12);\n');
cambia('        rows = run (*ft8_, &decodium::ft8::FT8DecodeWorker::decodeReady, r);\n',
`        r.hisgrid = fortranField (qEnvironmentVariable ("DRX_DXGRID"), 6);
        QString const passi = qEnvironmentVariable ("DRX_PASSI");
        if (passi.isEmpty ())
          {
            rows = run (*ft8_, &decodium::ft8::FT8DecodeWorker::decodeReady, r);
          }
        else
          {
            QVector<short> const intero = r.audio;
            QElapsedTimer finale;
            for (QString const& passo : passi.split (QLatin1Char (','), Qt::SkipEmptyParts))
              {
                QStringList const v = passo.split (QLatin1Char (':'));
                if (v.size () != 4) continue;
                r.nzhsym = std::clamp (v[0].toInt (), 41, 50);
                r.ndepth = std::clamp (v[1].toInt (), 1, 4);
                r.lft8apon = v[2].toInt () ? 1 : 0;
                int ms = v[3].toInt ();
                if (r.nzhsym >= 50 && !finale.isValid ()) finale.start ();
                if (ms < 0)
                  {
                    ms = std::min (10500, -ms - static_cast<int> (finale.isValid () ? finale.elapsed () : 0));
                    if (ms < 2500)
                      {
                        writeOut (QStringLiteral ("# passo %1 saltato, restano %2 ms\\n").arg (passo).arg (ms));
                        continue;
                      }
                  }
                r.maxDecodeMs = ms;
                r.serial = ++serial_;
                r.audio = intero;
                r.audio.resize (std::min<qsizetype> (intero.size (), r.nzhsym * 3456));
                r.lmultift8 = 1;
                r.napwid = 5;
                r.supplemental = r.ndepth >= 4;
                QElapsedTimer orologio;
                orologio.start ();
                QStringList const nuove = run (*ft8_, &decodium::ft8::FT8DecodeWorker::decodeReady, r);
                rows += nuove;
                writeOut (QStringLiteral ("# passo %1 limite %2 ms, speso %3 ms, righe %4\\n")
                              .arg (passo).arg (ms).arg (orologio.elapsed ()).arg (nuove.size ()));
              }
          }
`);
fs.writeFileSync(f, crlf ? s.replace(/\n/g, '\r\n') : s);
console.log('decodium-rx-finestra: valori della finestra applicati a ' + f);
