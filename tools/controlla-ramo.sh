#!/bin/bash
# controlla-ramo.sh [ramo-base]   (di serie rel1100)
# IC8TEM-Claude (17/12, voce 471, IC8TEM: «procedi» sulla proposta 5 di docs/CRITICITA-E-LEZIONI.md): ogni sessione lo
# lancia all'inizio, dalla sua cartella di lavoro, prima di toccare il codice. Fra il 14 e il 16/12 alcune sessioni
# sono partite dalla 1.10.0 (ramo collaudo) invece che da rel1100: conflitti all'unione e lavoro rifatto.
# Esce con 0 se HEAD contiene la punta del ramo base, con 1 se no (e dice come riportarlo), con 2 se manca qualcosa.
base="${1:-rel1100}"
git rev-parse --git-dir >/dev/null 2>&1 || { echo "controlla-ramo: qui non c'e' un repository git" >&2; exit 2; }
punta=$(git rev-parse -q --verify "$base^{commit}") || { echo "controlla-ramo: ramo $base non trovato" >&2; exit 2; }
ramo=$(git rev-parse --abbrev-ref HEAD)
if git merge-base --is-ancestor "$punta" HEAD; then
  echo "OK: $ramo contiene $base ($(git rev-parse --short "$punta"))."
  exit 0
fi
mancano=$(git rev-list --count HEAD.."$punta")
miei=$(git rev-list --count "$punta"..HEAD)
echo "ATTENZIONE: $ramo NON contiene la punta di $base ($(git rev-parse --short "$punta")): mancano $mancano commit di $base."
if [ "$miei" -eq 0 ]; then
  echo "Il ramo non ha commit suoi: portalo avanti con  git merge --ff-only $base"
else
  # ramo partito dalla 1.10.0 o da un'altra base? lo dice la base comune
  mb=$(git merge-base "$punta" HEAD)
  echo "Il ramo ha $miei commit suoi, partiti da $(git log -1 --format='%h %s' "$mb" | cut -c1-90)."
  echo "Se il lavoro e' appena iniziato, riportalo su $base (git rebase $base, oppure git merge $base) prima di"
  echo "andare avanti; se e' gia' avanti, chiedi alla sessione generale come unirlo."
fi
exit 1
