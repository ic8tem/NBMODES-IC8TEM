#!/usr/bin/env python3
# NBMODES-IC8TEM (L2a, 4/12): porta in translations/wsjtx_*.ts le traduzioni di JTDX (GPL v3) per le
# stringhe che NBMODES ha in comune con JTDX: stesso contesto e stesso testo inglese.
#
# Uso:  python tools/import-jtdx-translations.py <cartella con jtdx_<locale>.ts> [translations]
# I jtdx_<locale>.ts si ottengono dai .qm dentro l'eseguibile di JTDX con lconvert (qm -> ts).
#
# Prudente (revisione avversaria del 4/12):
# - lingue gia' presenti: riempie solo le voci «unfinished» VUOTE; bozze e traduzioni esistenti
#   non si toccano
# - lingue nuove: crea wsjtx_<lingua>.ts dalle sorgenti di wsjtx_it.ts (l'elenco piu' completo, con
#   le stringhe NBMODES); quello che JTDX non ha resta da tradurre e si vede in inglese
# - niente corrispondenze da un altro contesto (il MainWindow di JTDX e' un'altra finestra)
# - si scartano: testi corti (< 4 lettere), nomi di tasti, segnaposto %1 diversi, tag HTML o entita'
#   diverse, a capo o spazi ai bordi diversi, caratteri invisibili, testo uguale all'inglese, «JTDX»
#   dove l'originale non lo dice, scorciatoie & che collidono con un'altra voce dello stesso contesto,
#   e le voci che la revisione ha trovato sbagliate (BLOCK)
# - ogni voce importata porta <translatorcomment>JTDX 2.2.160-rc9</translatorcomment>
import html
import os
import re
import sys
import xml.etree.ElementTree as ET

TAG = 'JTDX 2.2.160-rc9'
EXISTING = {'ca': 'ca_ES', 'da': 'da_DK', 'es': 'es_ES', 'hu': 'hu_HU', 'ja': 'ja_JP', 'pl': 'pl_PL',
            'ru': 'ru_RU', 'uk': 'uk_UA', 'zh': 'zh_CN', 'zh_TW': 'zh_HK'}
NEW = {'fr': 'fr_FR', 'pt': 'pt_PT', 'pt_BR': 'pt_BR', 'sv': 'sv_SE', 'tr': 'tr_TR', 'et': 'et_EE',
       'hr': 'hr_HR', 'lv': 'lv_LV'}
# (lingua o '*', testo inglese) trovati sbagliati dalla revisione del 4/12
BLOCK = {
    ('*', 'TextLabel'),
    ('*', "DX Lab Suite Commander didn't respond correctly polling mode: "),
    ('*', 'Force Control Lines'),
    ('*', 'SslHandshakeFailed'),
    ('*', 'DatagramTooLarge'),
    ('*', 'Too many redirects'),
    ('uk', 'Ham Radio Deluxe retries exhausted sending command "%1"'),
    ('uk', 'Non-recoverable error, audio output device not usable at this time.'),
    ('pt_BR', 'Inverse text/background color'),
    ('pt_BR', 'Transmitted message'),
    ('fr', 'Pwr'),
    ('fr', ' Hz'),
    ('ca', 'Hamlib successfully reverted'),
}
BLOCK_RE = [re.compile(r'YYYY', re.I), re.compile(r'^(Ctrl|Alt|Shift)\+|^F\d+$')]

def load_jtdx(path):
    by_ctx = {}
    for c in ET.parse(path).getroot().iter('context'):
        name = c.findtext('name')
        for m in c.iter('message'):
            if m.get('numerus') == 'yes':
                continue
            src = m.findtext('source')
            t = m.find('translation')
            if src is None or t is None or t.get('type') in ('unfinished', 'obsolete', 'vanished'):
                continue
            text = t.text or ''
            if text.strip():
                by_ctx[(name, src)] = text
    return by_ctx

PLACE = re.compile(r'%L?\d+|%n')
TAGNAME = re.compile(r'</?([a-zA-Z][\w]*)')
ENTITY = re.compile(r'&(#?\w+);')
INVISIBLE = re.compile('[​‌‍⁠﻿]')

def accel(s):
    """lettera della scorciatoia & (minuscola) o None; && e le entita' non contano"""
    t = ENTITY.sub('', s).replace('&&', '')
    i = t.find('&')
    return t[i + 1].lower() if 0 <= i < len(t) - 1 else None

def compatible(lang, src, tr):
    if ('*', src) in BLOCK or (lang, src) in BLOCK or any(r.search(src) for r in BLOCK_RE):
        return False
    if len(re.sub(r'[^\w]', '', src)) < 4:
        return False
    if tr.strip() == src.strip() or INVISIBLE.search(tr):
        return False
    if 'jtdx' in tr.lower() and 'jtdx' not in src.lower():
        return False
    if sorted(PLACE.findall(src)) != sorted(PLACE.findall(tr)):
        return False
    if sorted(n.lower() for n in TAGNAME.findall(src)) != sorted(n.lower() for n in TAGNAME.findall(tr)):
        return False
    if sorted(ENTITY.findall(src)) != sorted(ENTITY.findall(tr)) or re.search(r'&\s+\w+;', tr):
        return False
    if src.count('\n') != tr.count('\n'):
        return False
    if src[:1].isspace() != tr[:1].isspace() or src[-1:].isspace() != tr[-1:].isspace():
        return False
    if (accel(src) is None) != (accel(tr) is None):
        return False
    return True

def esc(s):
    return (s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')
             .replace('"', '&quot;').replace("'", '&apos;'))

CTX_RE = re.compile(r'[ \t]*<context>.*?</context>\n?', re.S)
NAME_RE = re.compile(r'<name>(.*?)</name>', re.S)
MSG_RE = re.compile(r'(?P<indent>[ \t]*)<message(?P<attrs>[^>]*)>(?P<body>.*?)</message>(?P<nl>\n?)', re.S)
SRC_RE = re.compile(r'<source>(.*?)</source>', re.S)
TR_RE = re.compile(r'(?P<indent>[ \t]*)<translation(?P<attrs>[^>]*?)(?:/>|>(?P<text>.*?)</translation>)', re.S)
TCOMMENT_RE = re.compile(r'[ \t]*<translatorcomment>.*?</translatorcomment>\n', re.S)

def shown(body, new_language):
    """testo che l'utente vede per questa voce (traduzione finita, altrimenti l'inglese)"""
    tm = TR_RE.search(body)
    src = html.unescape(SRC_RE.search(body).group(1))
    if tm is None or new_language:
        return src
    attrs = tm.group('attrs') or ''
    text = html.unescape(tm.group('text') or '')
    if 'type=' in attrs and 'type="unfinished"' not in attrs:
        return None   # obsoleta
    return text if text.strip() and 'type="unfinished"' not in attrs else src

def process(text, by_ctx, lang, new_language):
    stats = {'filled': 0, 'left': 0, 'accel': 0}

    def do_ctx(cm):
        block = cm.group(0)
        ctx = html.unescape(NAME_RE.search(block).group(1))
        msgs = list(MSG_RE.finditer(block))
        # scorciatoie gia' in uso nel contesto (testo mostrato), per non crearne di doppie
        used = {}
        for mm in msgs:
            s = shown(mm.group('body'), new_language)
            a = accel(s) if s else None
            if a:
                used[a] = used.get(a, 0) + 1

        def do_msg(mm):
            attrs, body = mm.group('attrs'), mm.group('body')
            numerus = 'numerus="yes"' in attrs
            tm = TR_RE.search(body)
            if tm is None:
                return mm.group(0)
            tattrs = tm.group('attrs') or ''
            if re.search(r'type="(obsolete|vanished)"', tattrs):
                return '' if new_language else mm.group(0)   # lingua nuova: niente voci vecchie in italiano
            unfinished = 'type="unfinished"' in tattrs
            if not new_language and (not unfinished or (tm.group('text') or '').strip()):
                return mm.group(0)   # traduzione o bozza esistente: non si tocca
            if new_language:
                body = TCOMMENT_RE.sub('', body)   # le note del traduttore italiano non valgono qui
                tm = TR_RE.search(body)
            src = html.unescape(SRC_RE.search(body).group(1))
            tr = None
            if not numerus:
                cand = by_ctx.get((ctx, src))
                if cand is not None and compatible(lang, src, cand):
                    a_old, a_new = accel(src), accel(cand)
                    if a_new and a_new != a_old and used.get(a_new, 0) > 0:
                        stats['accel'] += 1   # la scorciatoia nuova collide nel contesto
                    else:
                        tr = cand
                        if a_new != a_old:
                            if a_old:
                                used[a_old] -= 1
                            if a_new:
                                used[a_new] = used.get(a_new, 0) + 1
            ind = tm.group('indent')
            if tr is not None:
                new_tr = '%s<translatorcomment>%s</translatorcomment>\n%s<translation>%s</translation>' % (
                    ind, TAG, ind, esc(tr))
                stats['filled'] += 1
            else:
                stats['left'] += 1
                if not new_language:
                    return mm.group(0)
                if numerus:
                    new_tr = '%s<translation type="unfinished">\n%s    <numerusform></numerusform>\n%s</translation>' % (ind, ind, ind)
                else:
                    new_tr = '%s<translation type="unfinished"></translation>' % ind
            body = body[:tm.start()] + new_tr + body[tm.end():]
            return '%s<message%s>%s</message>%s' % (mm.group('indent'), attrs, body, mm.group('nl'))

        out = MSG_RE.sub(do_msg, block)
        return out if '<message' in out else ''   # contesto rimasto vuoto: via

    return CTX_RE.sub(do_ctx, text), stats

def main():
    jdir = sys.argv[1]
    tdir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), '..', 'translations')
    for nb, jl in EXISTING.items():
        by_ctx = load_jtdx(os.path.join(jdir, 'jtdx_%s.ts' % jl))
        p = os.path.join(tdir, 'wsjtx_%s.ts' % nb)
        text = open(p, encoding='utf-8', newline='').read()
        out, st = process(text, by_ctx, nb, False)
        open(p, 'w', encoding='utf-8', newline='').write(out)
        print('%-6s da JTDX %-6s: %4d voci riempite (%d scartate per scorciatoia doppia)' % (nb, jl, st['filled'], st['accel']))
    template = open(os.path.join(tdir, 'wsjtx_it.ts'), encoding='utf-8', newline='').read()
    for nb, jl in NEW.items():
        by_ctx = load_jtdx(os.path.join(jdir, 'jtdx_%s.ts' % jl))
        text = re.sub(r'<TS version="([^"]*)" language="[^"]*"', r'<TS version="\1" language="%s"' % jl,
                      template, count=1)
        out, st = process(text, by_ctx, nb, True)
        open(os.path.join(tdir, 'wsjtx_%s.ts' % nb), 'w', encoding='utf-8', newline='').write(out)
        print('%-6s nuova da %-6s: %4d tradotte, %4d da tradurre (%d scartate per scorciatoia doppia)' % (
            nb, jl, st['filled'], st['left'], st['accel']))

if __name__ == '__main__':
    main()
