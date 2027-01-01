# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · **Français** · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Nouveautés de la 1.19.0

### Décodage

- **MSK144 :** le décodeur de MSHV travaille maintenant aussi en MSK144, à côté de celui de WSJT-X. En plus : l'aide des deux indicatifs connus (marque «a2»), la recherche du signal faible sous le signal fort et une correction d'erreurs plus poussée. Tout s'ajoute à ce qui était déjà décodé.
- **FSK441 :** une ligne «(N)» entière avec les deux bons indicatifs fait avancer le QSO. Les lignes sans rien de reconnaissable sont en gris. **Non lus : N** garde les 20 derniers pings qui n'ont pas été lus : un clic suffit pour réessayer.
- **FT8, plus de signaux faibles :** davantage de passes dans la phase tardive, les plus lourdes seulement sur les PC rapides. Les signaux à la limite sont en gris avec «?» : ils ne lancent aucune réponse automatique et ne vont pas vers PSK Reporter.
- **FT8, dB comme WSJT-X :** les reports envoyés aux stations fortes sont plus élevés qu'avant.
- **FT4 :** une passe de plus pour les signaux faibles et moins de travail pour le PC. Le moteur sensible est toujours activé et il n'y a rien à choisir.
- **QO-100 et satellites :** avec **Récupération de la dérive** activée, les signaux FT8 qui glissent en fréquence sont récupérés, à partir de 144 MHz. Désactivée par défaut, réservée aux PC rapides.
- **Q65 :** on voit combien de périodes sont additionnées dans la moyenne. En EME, un avertissement arrive 10, 3 et 1 minute avant la fin de la fenêtre Lune commune.
- **Fiabilité d'une ligne :** laissez la souris sur une ligne FT8 ou FT4 et l'info-bulle indique «sûre», «bonne» ou «à la limite».

### Sécurité en émission

- **Gardien du PTT** (Windows) : un petit programme séparé relâche le PTT si NBMODES plante ou s'il est fermé de force.
- **TX sans l'opérateur :** elle s'arrête après le nombre de minutes que vous choisissez. Désactivé par défaut, dans Paramètres › Général.
- **Décodeur qui ne redémarre pas :** NBMODES reste ouvert, coupe la TX et réessaie après 5, 15 et 60 secondes. En MSK144 vous pouvez continuer à émettre.
- **Multi Answer** est toujours désactivé au démarrage de NBMODES.
- **Fermeture pendant un QSO :** vous pouvez choisir **Fermer à la fin du QSO**.
- **Hound :** les minutes d'appel se règlent dans les Paramètres.

### Fenêtres

- **Menu toujours visible** (IK0NHT, Pierluigi) : la case qui le masquait n'existe plus.
- **Stations déjà contactées barrées dans tous les messages** (IZ8EDJ, Oreste), et pas seulement dans les CQ et les 73.
- **Avertissement «vous appelle»** (IZ0BTV, Simone) : avec «CQ: Aucun», il reste à l'écran tant que quelqu'un vous appelle. S'il y a plusieurs avertissements, ils s'affichent à tour de rôle.
- **Deux thèmes à contraste élevé**, noir et blanc, et des thèmes sombres plus lisibles.
- **Ctrl et la molette de la souris** changent la taille des décodages. Les lignes alternées sont dans le menu Affichage.
- **Double écoute** (IK0NHT) : «[S]» marque les lignes entendues seulement par le SDR. L'écoute large bande couvre aussi 160 et 80 mètres.

### Log, réseau et fichiers

- **eQSL, QRZ et Club Log :** sans réseau, les QSO attendent et partent tout seuls. **Non envoyés**, dans la fenêtre Log, dit lesquels manquent et pourquoi. Après une correction, NBMODES demande s'il faut renvoyer le QSO.
- **Mot de passe eQSL** dans le trousseau du système, et non plus en clair. Si vous revenez à une version plus ancienne, vous devrez le saisir à nouveau.
- **États US par bande :** un tableau des États contactés et confirmés, dans le menu de la fenêtre Log.
- **JTAlert et GridTracker** reçoivent aussi les lignes masquées par les filtres. Un autre programme ne peut plus fermer NBMODES.
- **KiwiSDR :** ce qu'il entend ne va plus ni vers PSK Reporter ni vers LiveCQ.
- **Fichiers WAV enregistrés :** 5 Go au maximum, ou la taille que vous choisissez. La première fois, un avertissement arrive trois jours avant toute suppression.
- **10 dernières minutes d'audio** à décoder de nouveau. Désactivé par défaut.
- **Paramètres endommagés :** NBMODES rétablit tout seul la copie d'un jour précédent et vous le dit.
- **Configurations de WSJT-X** importables en profils complets.

### Plus léger

- Les moteurs de MSHV réservent 71 à 78 Mo de mémoire en moins, et le journal est écrit beaucoup moins souvent sur le disque.

Ces fonctions ont été testées sur un PC, pas encore sur l'air. Si vous les utilisez, dites-nous comment cela s'est passé.

---

## Nouveautés de la 1.18.0

### QSO et décodage

- **Multi Answer, TX qui restait coupée** (IZ0BTV, Simone) : NBMODES revient maintenant de lui-même au CQ, même quand l'autre station ne reçoit pas votre RR73 et répète le report. Le journal indique pourquoi la TX s'est coupée. Le RR73 repart aussitôt, même avec «CQ:» désactivé.
- **Multi Answer avec plusieurs slots** (IW0QOX, Andrea) : les stations qui ont déjà clos le QSO reçoivent 73, et non un autre RR73.
- **Locator douteux :** en FT8 et FT4, une marque «⚠» signale un locator loin du pays de l'indicatif. La ligne reste, mais elle ne compte pas comme nouveau carré.
- **Indicatif et locator sans CQ** (IZ7NLJ, Fabio) : «IZ0DZX JN61» n'est plus affiché comme Japon ; le pays est celui de l'indicatif.
- **Double clic sur le 73 d'un indicatif composé** (IZ7NLJ) : sur une ligne comme «IU5SEY/7 \<E21EIC\> 73», c'est maintenant E21EIC qui est appelé. Avant, le DX précédent était conservé et recevait le 73.
- **MSK144 :** un essai de plus sur les pings où la phase du signal se déplace. Il s'ajoute au décodeur précédent sans le modifier.
- **FSK441, second décodeur (N) :** il est maintenant activé par défaut, et une fois aussi pour ceux qui mettent à jour. Si vous le désactivez, il reste désactivé.
- **FT8, moins de reports erronés :** ceux que le décodeur reprenait de la période précédente ont disparu.
- **Avertissement Hound :** un message vous prévient si Hound ou SuperHound est activé sur la fréquence d'appel FT8 habituelle.

### Fenêtres

- **Des fenêtres qui s'adaptent mieux :** à taille égale, l'aspect est toujours le même, et les boutons se resserrent au lieu de dépasser du bord.
- **Les mêmes commandes dans toutes les vues.** Celles d'un seul mode ne s'affichent que dans ce mode.
- **Compteur de QSO et de carrés** pour le mode en cours.
- **Fenêtre Log triée par date et heure** (IC8FAX).
- **Couleur sur toutes les lignes** (IK3BNO, Emiliano) : activée d'origine, et une fois aussi pour ceux qui mettent à jour.
- **Cascade avec l'échelle en haut** (IC8AIK, Mario) : au choix, dans le bouton des lignes et de l'heure du spectre.
- **Thèmes sombres :** le vert «déjà contacté» est plus foncé et le texte est lisible.
- **Indicatifs entre \< \> plus petits** (IZ7NLJ) : un choix du menu Affichage, désactivé par défaut. Les longues lignes prennent moins de place et le pays se lit mieux.
- **Liste des fréquences** (IZ7NLJ) : dans Paramètres › Général, vous choisissez sa police et son alignement. La page Fréquences a trois onglets internes et les filtres Bande et Mode, et reste lisible même en 1024x768.
- **Vue JTDX** (IZ7NLJ) : la barre entre les deux fenêtres de décodages peut être tirée plus à droite.

### Radio et SDR

- **Clic sur le mode** (IK0NHT, Pierluigi) : ramène la radio en mode données si un autre programme l'a laissée en LSB ou CW.
- **IC-7610 comme SDR** (IK0XBX) : une seule entrée, «IC-7610 (automatique)», trouve seule la bonne voie.
- **KiwiSDR et SDR en réseau :** collez l'adresse de la page web ; les derniers récepteurs utilisés et les favoris sont conservés.
- **MAP65 et QMAP avec plus de récepteurs :** RTL-SDR, Airspy, HackRF, SoapySDR et HPSDR, aussi avec deux antennes. Linrad fonctionne comme avant. Ils suivent la radio même avec le SDR sur sa sortie FI.
- **Large bande en onglets** (IK0NHT) : HF et 50 MHz, VHF avec transverter, MAP65 et QMAP, chacun avec ses propres canaux.
- **MSKMAP, expérimental :** un programme séparé qui décode le MSK144 sur toute la largeur du SDR. Un double clic sur une station et NBMODES y va, avec l'indicatif déjà rempli ; c'est vous qui activez la TX.
- **Profils** (DK5EW) : l'indicatif et le locator sont déjà remplis, et un bouton crée le profil pour une autre radio. **Transformer en profil pour une radio…** donne sa propre radio et son propre audio à un profil qui ne changeait que l'indicatif.

### Réseau et log

- **LiveCQ de N6NU :** vous pouvez envoyer vos décodages et lire ceux des autres. Désactivé par défaut.
- **DX cluster** (IC8FAX) : police au choix, réglages dans la même fenêtre, spot automatique de chaque QSO (désactivé par défaut).
- **LoTW** (DD0VF, Steffen) : une date de fin au choix, et les options s'ouvrent aussi depuis les Filtres.
- **QRZ et Club Log** (IU8MHG, Gianni) : les espaces copiés avec la clé sont supprimés, et la clé peut être ressaisie depuis le menu.
- **Importer des QSO de Log4OM et CQRLOG :** fréquence, jour et heure sont justes. Si vous aviez déjà importé depuis CQRLOG ou un autre journal SQLite, supprimez ces QSO avant de réimporter, sinon ils seront en double.
- **État US plus exact :** quand un carré couvre plusieurs États, le locator de CALL3 est utilisé, et l'État va aussi dans le log. **Compléter les États américains manquants…**, dans le menu de la fenêtre Log, complète les anciens QSO : il montre d'abord les chiffres et demande confirmation.
- **Fichiers WAV enregistrés** gardés aussi **1 jour** seulement : Fichier › Enregistrer › Conserver les fichiers WAV enregistrés.

### Plus léger

- L'enregistrement horaire de CALL3.TXT passe d'environ 3,5 à 0,3 seconde. Le panneau des commandes n'est plus remesuré à chaque début et fin de TX. Hors FT8 et FT4, environ 50 Mo sont libérés.

Ces fonctions ont été testées sur un PC, pas encore sur l'air. Si vous les utilisez, dites-nous comment cela s'est passé.
