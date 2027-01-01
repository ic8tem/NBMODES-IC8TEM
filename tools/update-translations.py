#!/usr/bin/env python3
# IC8TEM-Claude (4/12, L2a): aggiorna translations/wsjtx_*.ts con lupdate (Qt 5.15) SENZA perdere
# traduzioni. Le stringhe nuove del codice NBMODES entrano in ogni lingua come «unfinished» vuote
# (si vedono in inglese finche' qualcuno non le traduce); nessuna traduzione viene inventata.
#
# Uso (dalla radice del repo, Python di MSYS2):
#   C:/msys64/ucrt64/bin/python.exe tools/update-translations.py --backup <cartella> [--qm <cartella>]
#                                                                 [--lupdate exe] [--lrelease exe]
#                                                                 [lingua ...]
# Senza lingue aggiorna tutti i translations/wsjtx_*.ts.
#
# Perche' non UPDATE_TRANSLATIONS di CMake: richiede la cartella di build e «make clean» cancella i .ts.
#
# Prudenza (IC8TEM-Claude 4/12, L2a):
# - elenco dei sorgenti IDENTICO a quello di CMake (wsjt_qt_CXXSRCS, wsjtx_CXXSRCS, wsjt_qt_UISRCS,
#   wsjtx_UISRCS da CMake/Sources.cmake), stessa opzione -I della radice
# - euristiche di lupdate spente (sametext, similartext, number): niente traduzioni copiate da altri
#   contesti o da testi simili (stessa regola «solo stesso contesto» di 9047d929d)
# - MAI -no-obsolete
# - lupdate non vede le stringhe tradotte tramite funzioni di comodo (es. T() in NbmUpdater.cpp,
#   NbmSettingsImport.cpp) e le segna «vanished»: lrelease le scarterebbe e l'italiano curato a mano
#   perderebbe ~270 voci. Passo di ripristino: ogni voce che PRIMA era attiva con testo (finita o
#   bozza) e DOPO risulta vanished/obsolete torna al tipo di prima. Il testo non si tocca mai.
# - IC8TEM-Claude (4/12, L2a, revisione): si ripristina SOLO se il testo inglese c'e' ancora nei
#   sorgenti di CMake (come letterale "..." nel C++ o come <string> nei .ui). Un testo cancellato o
#   riformulato nel codice resta «vanished» come lo segna lupdate: il traduttore vede che e' cambiato
#   e la voce morta non viene piu' contata tra le finite. Le finite perse per questo motivo sono
#   ammesse dai controlli e stampate a parte («morte»).
# - controlli per ogni file, e se uno fallisce si rimettono TUTTI i .ts dalla copia di sicurezza:
#   finite attive dopo >= prima; nessun testo tradotto cambiato; ogni voce nuova e' unfinished e
#   vuota; xmllint --noout; lrelease (se --qm) con finite >= quelle della copia di sicurezza
import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LISTS = ['wsjt_qt_CXXSRCS', 'wsjtx_CXXSRCS', 'wsjt_qt_UISRCS', 'wsjtx_UISRCS']
BIN = 'C:/msys64/ucrt64/bin'
# voce 709: NbmIqSource e NbmIqPrograms stanno nella libreria nbm_iq_source (CMakeLists.txt)
EXTRA_SRCS = ['widgets/mainwindow_qso.cpp', 'widgets/NbmIqSource.cpp', 'widgets/NbmIqPrograms.cpp']


def find_tool(name, given):
    if given:
        return given
    for cand in (os.path.join(BIN, name + '-qt5.exe'), shutil.which(name + '-qt5'), shutil.which(name)):
        if cand and os.path.exists(cand):
            return cand
    sys.exit('strumento non trovato: ' + name)


def cmake_sources():
    # IC8TEM-Claude (4/12, L2a): stessi file che CMake passa a qt5_create_translation
    txt = open(os.path.join(ROOT, 'CMake', 'Sources.cmake'), encoding='utf-8').read()
    txt = re.sub(r'#[^\n]*', '', txt)
    out = []
    for m in re.finditer(r'(set|list)\s*\(\s*(APPEND\s+)?(\w+)(.*?)\)', txt, re.S):
        if m.group(3) in LISTS:
            for tok in m.group(4).split():
                if tok.startswith('$') or tok in out:
                    continue
                if os.path.exists(os.path.join(ROOT, tok)):
                    out.append(tok)
                else:
                    print('  (manca nel repo, saltato: %s)' % tok)
    # IC8TEM-Claude (4/12, L2a, revisione): file del programma aggiunti in CMakeLists.txt con
    # target_sources (wsjtx ...) fuori da Sources.cmake (solo quelli sempre compilati, non i test);
    # CMakeLists.txt li passa anche a qt5_create_translation
    for tok in EXTRA_SRCS:
        if tok not in out and os.path.exists(os.path.join(ROOT, tok)):
            out.append(tok)
    return out


def msg_key(ctx, m):
    return (ctx, m.findtext('source'), m.findtext('comment'))


def msg_state(m):
    t = m.find('translation')
    typ = t.get('type') if t is not None else None
    if t is None:
        return typ, ''
    forms = t.findall('numerusform')
    if forms:
        # IC8TEM-Claude (4/12, L2a): plurali confrontati forma per forma; lupdate porta il numero di
        # <numerusform> a quello della lingua (le forme vuote in coda non contano)
        parts = [f.text or '' for f in forms]
        while parts and parts[-1] == '':
            parts.pop()
        return typ, ''.join(parts)
    return typ, t.text or ''


def snapshot(path):
    # chiave (contesto, sorgente, commento) -> (tipo, testo)
    d = {}
    for c in ET.parse(path).getroot().iter('context'):
        n = c.findtext('name')
        for m in c.iter('message'):
            d[msg_key(n, m)] = msg_state(m)
    return d


def active_with_text(typ, text):
    return typ in (None, 'unfinished') and text.strip() != ''


def finished(d):
    return {k for k, (t, x) in d.items() if t is None and x.strip()}


CTX_RE = re.compile(r'<context>.*?</context>', re.S)
NAME_RE = re.compile(r'<name>(.*?)</name>', re.S)
MSG_RE = re.compile(r'<message[^>]*>.*?</message>', re.S)
TRTYPE_RE = re.compile(r'<translation type="(vanished|obsolete)">')
KEY_RE = re.compile(r'^((Ctrl|Shift|Alt|Meta)\+)+\S+$')


BS = chr(92)
LITJOIN_RE = re.compile(r'"\s*(?:u8|L|u|U)?"')


class CodeTexts:
    # IC8TEM-Claude (4/12, L2a, revisione): testi presenti nei sorgenti di CMake (piu' l'intestazione
    # .hpp/.h accanto a ogni .cpp), per distinguere le stringhe dietro funzioni di comodo da quelle
    # tolte o riformulate nel codice
    def __init__(self, srcs):
        code, ui = [], []
        files = list(srcs)
        for s in srcs:
            for ext in ('.hpp', '.h'):
                h = os.path.splitext(s)[0] + ext
                if os.path.exists(os.path.join(ROOT, h)) and h not in files:
                    files.append(h)
        for f in files:
            try:
                t = open(os.path.join(ROOT, f), encoding='utf-8', errors='replace').read()
            except OSError:
                continue
            (ui if f.endswith('.ui') else code).append(t)
        # letterali C++ spezzati su piu' righe ("abc" "def") riuniti in uno solo
        self.code = LITJOIN_RE.sub('', '\n'.join(code))
        self.ui = '\n'.join(ui)
        self.cache = {}

    def __contains__(self, s):
        if s not in self.cache:
            c = s.replace(BS, BS + BS).replace('"', BS + '"').replace('\n', BS + 'n')
            u = s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')
            self.cache[s] = (('"' + c + '"') in self.code or ('>' + u + '<') in self.ui
                             or ('>' + u.replace('"', '&quot;') + '<') in self.ui)
        return self.cache[s]


def restore(path, before, texts):
    # IC8TEM-Claude (4/12, L2a): rimette attive le voci che lupdate ha segnato vanished/obsolete ma che
    # prima erano attive con un testo; lavora sul testo del file per non cambiare il formato di lupdate.
    # Revisione: solo se il testo inglese e' ancora nel codice (texts); le altre restano vanished
    src = open(path, encoding='utf-8').read()
    restored = [0]
    dead = set()

    def fix_msg(mtext, ctx):
        tm = TRTYPE_RE.search(mtext)
        if not tm:
            # IC8TEM-Claude (4/12, L2a): lupdate rimette attiva una vecchia traduzione «vanished» se il
            # testo torna nel codice (stesso contesto): va bene, tranne per le scorciatoie da tastiera
            # («Umschalt+F6» non funziona senza qtbase_de caricato) -> restano vanished come prima
            if '<translation>' not in mtext or '+' not in mtext:
                return mtext
            m = ET.fromstring(mtext)
            old = before.get(msg_key(ctx, m))
            if old and old[0] in ('vanished', 'obsolete') and KEY_RE.match(m.findtext('source') or ''):
                restored[0] += 1
                return mtext.replace('<translation>', '<translation type="%s">' % old[0], 1)
            return mtext
        m = ET.fromstring(mtext)
        old = before.get(msg_key(ctx, m))
        if not old or not active_with_text(*old):
            return mtext
        if (m.findtext('source') or '') not in texts:
            dead.add(msg_key(ctx, m))
            return mtext
        new_tag = '<translation>' if old[0] is None else '<translation type="unfinished">'
        restored[0] += 1
        return mtext[:tm.start()] + new_tag + mtext[tm.end():]

    def fix_ctx(cm):
        ctext = cm.group(0)
        ctx = ET.fromstring('<n>' + NAME_RE.search(ctext).group(1) + '</n>').text
        return MSG_RE.sub(lambda mm: fix_msg(mm.group(0), ctx), ctext)

    out = CTX_RE.sub(fix_ctx, src)
    if out != src:
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(out)
    return restored[0], dead


def lrelease_counts(lrelease, ts, qm):
    r = subprocess.run([lrelease, ts, '-qm', qm], capture_output=True, text=True, encoding='utf-8',
                       errors='replace')
    m = re.search(r'Generated (\d+) translation\(s\) \((\d+) finished and (\d+) unfinished\)',
                  r.stdout + r.stderr)
    if r.returncode != 0 or not m:
        return None, (r.stdout + r.stderr).strip()
    return (int(m.group(2)), int(m.group(3))), (r.stdout + r.stderr).strip()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--backup', required=True, help='cartella per la copia di sicurezza dei .ts')
    ap.add_argument('--qm', help='cartella per i .qm di prova (controllo con lrelease)')
    ap.add_argument('--lupdate')
    ap.add_argument('--lrelease')
    ap.add_argument('langs', nargs='*')
    a = ap.parse_args()
    lupdate = find_tool('lupdate', a.lupdate)
    lrelease = find_tool('lrelease', a.lrelease) if a.qm else None
    xmllint = shutil.which('xmllint') or (os.path.join(BIN, 'xmllint.exe')
                                          if os.path.exists(os.path.join(BIN, 'xmllint.exe')) else None)
    os.chdir(ROOT)
    if a.langs:
        ts_files = ['translations/wsjtx_%s.ts' % l for l in a.langs]
    else:
        ts_files = sorted(p.replace('\\', '/') for p in glob.glob('translations/wsjtx_*.ts'))
    os.makedirs(a.backup, exist_ok=True)
    before = {}
    for ts in ts_files:
        shutil.copy2(ts, os.path.join(a.backup, os.path.basename(ts)))
        before[ts] = snapshot(ts)

    srcs = cmake_sources()
    texts = CodeTexts(srcs)
    lst = os.path.join(a.backup, 'lupdate-files.lst')
    with open(lst, 'w', encoding='utf-8') as f:
        f.write('\n'.join(srcs) + '\n')
    print('sorgenti (come CMake): %d file' % len(srcs))
    cmd = [lupdate, '-I', '.', '@' + lst, '-locations', 'absolute',
           '-disable-heuristic', 'sametext', '-disable-heuristic', 'similartext',
           '-disable-heuristic', 'number', '-ts'] + ts_files
    r = subprocess.run(cmd, capture_output=True, text=True, encoding='utf-8', errors='replace')
    log = os.path.join(a.backup, 'lupdate.log')
    with open(log, 'w', encoding='utf-8') as f:
        f.write(r.stdout + r.stderr)
    if r.returncode != 0:
        sys.exit('lupdate fallito (%d), vedi %s' % (r.returncode, log))

    failed = []
    for ts in ts_files:
        b = before[ts]
        n_rest, dead = restore(ts, b, texts)
        dead_fin = {k for k in dead if b[k][0] is None}
        after = snapshot(ts)
        fb, fa = finished(b), finished(after)
        errs = []
        if len(fa) < len(fb) - len(dead_fin):
            errs.append('finite %d < %d - %d morte' % (len(fa), len(fb), len(dead_fin)))
        lost = fb - fa - dead_fin
        if lost:
            errs.append('%d finite perse, es. %r' % (len(lost), sorted(lost, key=str)[0]))
        changed = [k for k in b if k in after and b[k][1] != after[k][1]]
        if changed:
            errs.append('%d testi cambiati, es. %r' % (len(changed), changed[0]))
        new = [k for k in after if k not in b]
        bad_new = [k for k in new if after[k][0] != 'unfinished' or after[k][1].strip()]
        if bad_new:
            errs.append('%d voci nuove non vuote, es. %r' % (len(bad_new), bad_new[0]))
        if xmllint:
            x = subprocess.run([xmllint, '--noout', ts], capture_output=True, text=True)
            if x.returncode != 0:
                errs.append('xmllint: ' + x.stderr.strip()[:200])
        qm_info = ''
        if a.qm:
            os.makedirs(a.qm, exist_ok=True)
            base = os.path.splitext(os.path.basename(ts))[0]
            c_old, o1 = lrelease_counts(lrelease, os.path.join(a.backup, os.path.basename(ts)),
                                        os.path.join(a.qm, base + '.prima.qm'))
            c_new, o2 = lrelease_counts(lrelease, ts, os.path.join(a.qm, base + '.qm'))
            # IC8TEM-Claude (4/12, L2a): lupdate elimina le voci «finite» con traduzione VUOTA il cui
            # testo non e' piu' nel codice; lrelease le contava, ma a runtime valgono come l'inglese
            gone_empty = sum(1 for k, (t, x) in b.items() if t is None and not x.strip()
                             and (k not in after or after[k][0] in ('vanished', 'obsolete')))
            if c_new is None:
                errs.append('lrelease: ' + o2[:200])
            elif c_old is not None and c_new[0] < c_old[0] - gone_empty - len(dead_fin):
                errs.append('lrelease finite %d < %d - %d vuote - %d morte' % (
                    c_new[0], c_old[0], gone_empty, len(dead_fin)))
            qm_info = ' qm finite %s->%s bozze %s->%s' % (
                c_old and c_old[0], c_new and c_new[0], c_old and c_old[1], c_new and c_new[1])
        unf_b = sum(1 for t, x in b.values() if t == 'unfinished')
        unf_a = sum(1 for t, x in after.values() if t == 'unfinished')
        print('%-28s finite %5d->%5d  unfinished %5d->%5d  nuove %4d  ripristinate %4d  morte %4d%s%s' % (
            ts, len(fb), len(fa), unf_b, unf_a, len(new), n_rest, len(dead), qm_info,
            ('  ERRORE: ' + '; '.join(errs)) if errs else ''))
        if errs:
            failed.append(ts)
    if failed:
        for ts in ts_files:
            shutil.copy2(os.path.join(a.backup, os.path.basename(ts)), ts)
        sys.exit('controlli falliti su %s: tutti i .ts rimessi dalla copia di sicurezza' % failed)
    print('OK: %d file aggiornati; log di lupdate in %s' % (len(ts_files), log))


if __name__ == '__main__':
    main()
