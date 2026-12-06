# IC8TEM-Claude (6/12): QTextBrowser segue i link interni solo verso <a name="...">: per ogni elemento
# con id (titoli dell'indice) aggiunge un'ancora con lo stesso nome. Uso: python qt-anchors.py file.html
import re, sys
p = sys.argv[1]
s = open(p, encoding='utf-8').read()
s = re.sub(r'(<h[1-6][^>]*\sid="([^"]+)"[^>]*>)', lambda m: m.group(1) + '<a name="%s"></a>' % m.group(2), s)
open(p, 'w', encoding='utf-8').write(s)
