---
title: "NBMODES-IC8TEM — Manuel d'utilisation"
subtitle: "Version 1.19.0 · janvier 2027"
lang: fr
toc-title: "Sommaire"
---

# Qu'est-ce que NBMODES

NBMODES-IC8TEM est un programme pour les modes numériques radioamateurs. Il est basé sur **WSJT-X 3.3.0-beta8** (K1JT et l'équipe WSJT) et en conserve tous les modes et décodeurs. Il ajoute des fonctions reprises de **JTDX** et de **MSHV** (LZ2HV) et d'autres écrites spécialement pour la VHF, le meteor scatter, l'EME et le DX en HF.

Le programme est conçu **aussi pour les PC anciens** : Windows 7, 4 Go de RAM et 2 cœurs suffisent. Chaque fonction lourde s'adapte à la puissance du PC, et l'usage de la RAM et du CPU se voit dans **Aide › Ressources (RAM et CPU)…**.

En bref, par rapport à WSJT-X vous avez :

- une fenêtre principale redessinée, avec une colonne de commandes à droite et des dispositions automatiques pour les petits écrans ;
- la **phase tardive** FT8/FT4, qui relit chaque période avec d'autres décodeurs et récupère les signaux les plus faibles ;
- le **Multi Answer** de MSHV (plusieurs QSO à la fois, messages composés) et la **Chasse W&P+** ;
- les modes meteor scatter de MSHV (FSK441, JTMS, ISCAT, JT6M) et un **affichage MS** pour les pings ;
- chat KST, DX cluster, aircraft scatter, fenêtre EME, rotor, alertes d'ouverture tropo/Es ;
- des sources SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) et l'**écoute large bande** en HF ;
- le **filtre a priori**, qui retient les décodages AP douteux jusqu'à leur confirmation ;
- des mises à jour automatiques avec confirmation, un journal détaillé et un bouton pour signaler les problèmes.

Ce manuel s'ouvre aussi dans le programme : **Aide › Manuel de NBMODES…** affiche une fenêtre avec un sommaire cliquable, la recherche (Ctrl+F) et le bouton **Ouvrir le PDF** pour l'imprimer.

> **À propos des noms.** Dans ce manuel les commandes sont écrites comme elles apparaissent en français : *Menu › Sous-menu › Élément*. Dans une autre langue les noms changent, mais la position reste la même. Depuis la 1.11.0 il y a un seul menu, **☰**, dans toutes les vues (aussi **Ctrl+Maj+M**) : *Fichier › …* veut dire *☰ › Fichier › …*.

# Nouveautés de la 1.19.0

## Décodage

- **MSK144 :** le décodeur de MSHV travaille maintenant aussi en MSK144, à côté de celui de WSJT-X. En plus : l'aide des deux indicatifs connus (marque «a2»), la recherche du signal faible sous le signal fort et une correction d'erreurs plus poussée. Tout s'ajoute à ce qui était déjà décodé.
- **FSK441 :** une ligne «(N)» entière avec les deux bons indicatifs fait avancer le QSO. Les lignes sans rien de reconnaissable sont en gris. **Non lus : N** garde les 20 derniers pings qui n'ont pas été lus : un clic suffit pour réessayer.
- **FT8, plus de signaux faibles :** davantage de passes dans la phase tardive, les plus lourdes seulement sur les PC rapides. Les signaux à la limite sont en gris avec «?» : ils ne lancent aucune réponse automatique et ne vont pas vers PSK Reporter.
- **FT8, dB comme WSJT-X :** les reports envoyés aux stations fortes sont plus élevés qu'avant.
- **FT4 :** une passe de plus pour les signaux faibles et moins de travail pour le PC. Le moteur sensible est toujours activé et il n'y a rien à choisir.
- **QO-100 et satellites :** avec **Récupération de la dérive** activée, les signaux FT8 qui glissent en fréquence sont récupérés, à partir de 144 MHz. Désactivée par défaut, réservée aux PC rapides.
- **Q65 :** on voit combien de périodes sont additionnées dans la moyenne. En EME, un avertissement arrive 10, 3 et 1 minute avant la fin de la fenêtre Lune commune.
- **Fiabilité d'une ligne :** laissez la souris sur une ligne FT8 ou FT4 et l'info-bulle indique «sûre», «bonne» ou «à la limite».

## Sécurité en émission

- **Gardien du PTT** (Windows) : un petit programme séparé relâche le PTT si NBMODES plante ou s'il est fermé de force.
- **TX sans l'opérateur :** elle s'arrête après le nombre de minutes que vous choisissez. Désactivé par défaut, dans Paramètres › Général.
- **Décodeur qui ne redémarre pas :** NBMODES reste ouvert, coupe la TX et réessaie après 5, 15 et 60 secondes. En MSK144 vous pouvez continuer à émettre.
- **Multi Answer** est toujours désactivé au démarrage de NBMODES.
- **Fermeture pendant un QSO :** vous pouvez choisir **Fermer à la fin du QSO**.
- **Hound :** les minutes d'appel se règlent dans les Paramètres.

## Fenêtres

- **Menu toujours visible** (IK0NHT, Pierluigi) : la case qui le masquait n'existe plus.
- **Stations déjà contactées barrées dans tous les messages** (IZ8EDJ, Oreste), et pas seulement dans les CQ et les 73.
- **Avertissement «vous appelle»** (IZ0BTV, Simone) : avec «CQ: Aucun», il reste à l'écran tant que quelqu'un vous appelle. S'il y a plusieurs avertissements, ils s'affichent à tour de rôle.
- **Deux thèmes à contraste élevé**, noir et blanc, et des thèmes sombres plus lisibles.
- **Ctrl et la molette de la souris** changent la taille des décodages. Les lignes alternées sont dans le menu Affichage.
- **Double écoute** (IK0NHT) : «[S]» marque les lignes entendues seulement par le SDR. L'écoute large bande couvre aussi 160 et 80 mètres.

## Log, réseau et fichiers

- **eQSL, QRZ et Club Log :** sans réseau, les QSO attendent et partent tout seuls. **Non envoyés**, dans la fenêtre Log, dit lesquels manquent et pourquoi. Après une correction, NBMODES demande s'il faut renvoyer le QSO.
- **Mot de passe eQSL** dans le trousseau du système, et non plus en clair. Si vous revenez à une version plus ancienne, vous devrez le saisir à nouveau.
- **États US par bande :** un tableau des États contactés et confirmés, dans le menu de la fenêtre Log.
- **JTAlert et GridTracker** reçoivent aussi les lignes masquées par les filtres. Un autre programme ne peut plus fermer NBMODES.
- **KiwiSDR :** ce qu'il entend ne va plus ni vers PSK Reporter ni vers LiveCQ.
- **Fichiers WAV enregistrés :** 5 Go au maximum, ou la taille que vous choisissez. La première fois, un avertissement arrive trois jours avant toute suppression.
- **10 dernières minutes d'audio** à décoder de nouveau. Désactivé par défaut.
- **Paramètres endommagés :** NBMODES rétablit tout seul la copie d'un jour précédent et vous le dit.
- **Configurations de WSJT-X** importables en profils complets.

## Plus léger

- Les moteurs de MSHV réservent 71 à 78 Mo de mémoire en moins, et le journal est écrit beaucoup moins souvent sur le disque.

Ces fonctions ont été testées sur un PC, pas encore sur l'air. Si vous les utilisez, dites-nous comment cela s'est passé.

# Nouveautés de la 1.18.0

## QSO et décodage

- **Multi Answer, TX qui restait coupée** (IZ0BTV, Simone) : NBMODES revient maintenant de lui-même au CQ, même quand l'autre station ne reçoit pas votre RR73 et répète le report. Le journal indique pourquoi la TX s'est coupée. Le RR73 repart aussitôt, même avec «CQ:» désactivé.
- **Multi Answer avec plusieurs slots** (IW0QOX, Andrea) : les stations qui ont déjà clos le QSO reçoivent 73, et non un autre RR73.
- **Locator douteux :** en FT8 et FT4, une marque «⚠» signale un locator loin du pays de l'indicatif. La ligne reste, mais elle ne compte pas comme nouveau carré.
- **Indicatif et locator sans CQ** (IZ7NLJ, Fabio) : «IZ0DZX JN61» n'est plus affiché comme Japon ; le pays est celui de l'indicatif.
- **Double clic sur le 73 d'un indicatif composé** (IZ7NLJ) : sur une ligne comme «IU5SEY/7 \<E21EIC\> 73», c'est maintenant E21EIC qui est appelé. Avant, le DX précédent était conservé et recevait le 73.
- **MSK144 :** un essai de plus sur les pings où la phase du signal se déplace. Il s'ajoute au décodeur précédent sans le modifier.
- **FSK441, second décodeur (N) :** il est maintenant activé par défaut, et une fois aussi pour ceux qui mettent à jour. Si vous le désactivez, il reste désactivé.
- **FT8, moins de reports erronés :** ceux que le décodeur reprenait de la période précédente ont disparu.
- **Avertissement Hound :** un message vous prévient si Hound ou SuperHound est activé sur la fréquence d'appel FT8 habituelle.

## Fenêtres

- **Des fenêtres qui s'adaptent mieux :** à taille égale, l'aspect est toujours le même, et les boutons se resserrent au lieu de dépasser du bord.
- **Les mêmes commandes dans toutes les vues.** Celles d'un seul mode ne s'affichent que dans ce mode.
- **Compteur de QSO et de carrés** pour le mode en cours.
- **Fenêtre Log triée par date et heure** (IC8FAX).
- **Couleur sur toutes les lignes** (IK3BNO, Emiliano) : activée d'origine, et une fois aussi pour ceux qui mettent à jour.
- **Cascade avec l'échelle en haut** (IC8AIK, Mario) : au choix, dans le bouton des lignes et de l'heure du spectre.
- **Thèmes sombres :** le vert «déjà contacté» est plus foncé et le texte est lisible.
- **Indicatifs entre < > plus petits** (IZ7NLJ) : un choix du menu Affichage, désactivé par défaut. Les longues lignes prennent moins de place et le pays se lit mieux.
- **Liste des fréquences** (IZ7NLJ) : dans Paramètres › Général, vous choisissez sa police et son alignement. La page Fréquences a trois onglets internes et les filtres Bande et Mode, et reste lisible même en 1024x768.
- **Vue JTDX** (IZ7NLJ) : la barre entre les deux fenêtres de décodages peut être tirée plus à droite.

## Radio et SDR

- **Clic sur le mode** (IK0NHT, Pierluigi) : ramène la radio en mode données si un autre programme l'a laissée en LSB ou CW.
- **IC-7610 comme SDR** (IK0XBX) : une seule entrée, «IC-7610 (automatique)», trouve seule la bonne voie.
- **KiwiSDR et SDR en réseau :** collez l'adresse de la page web ; les derniers récepteurs utilisés et les favoris sont conservés.
- **MAP65 et QMAP avec plus de récepteurs :** RTL-SDR, Airspy, HackRF, SoapySDR et HPSDR, aussi avec deux antennes. Linrad fonctionne comme avant. Ils suivent la radio même avec le SDR sur sa sortie FI.
- **Large bande en onglets** (IK0NHT) : HF et 50 MHz, VHF avec transverter, MAP65 et QMAP, chacun avec ses propres canaux.
- **MSKMAP, expérimental :** un programme séparé qui décode le MSK144 sur toute la largeur du SDR. Un double clic sur une station et NBMODES y va, avec l'indicatif déjà rempli ; c'est vous qui activez la TX.
- **Profils** (DK5EW) : l'indicatif et le locator sont déjà remplis, et un bouton crée le profil pour une autre radio. **Transformer en profil pour une radio…** donne sa propre radio et son propre audio à un profil qui ne changeait que l'indicatif.

## Réseau et log

- **LiveCQ de N6NU :** vous pouvez envoyer vos décodages et lire ceux des autres. Désactivé par défaut.
- **DX cluster** (IC8FAX) : police au choix, réglages dans la même fenêtre, spot automatique de chaque QSO (désactivé par défaut).
- **LoTW** (DD0VF, Steffen) : une date de fin au choix, et les options s'ouvrent aussi depuis les Filtres.
- **QRZ et Club Log** (IU8MHG, Gianni) : les espaces copiés avec la clé sont supprimés, et la clé peut être ressaisie depuis le menu.
- **Importer des QSO de Log4OM et CQRLOG :** fréquence, jour et heure sont justes. Si vous aviez déjà importé depuis CQRLOG ou un autre journal SQLite, supprimez ces QSO avant de réimporter, sinon ils seront en double.
- **État US plus exact :** quand un carré couvre plusieurs États, le locator de CALL3 est utilisé, et l'État va aussi dans le log. **Compléter les États américains manquants…**, dans le menu de la fenêtre Log, complète les anciens QSO : il montre d'abord les chiffres et demande confirmation.
- **Fichiers WAV enregistrés** gardés aussi **1 jour** seulement : Fichier › Enregistrer › Conserver les fichiers WAV enregistrés.

## Plus léger

- L'enregistrement horaire de CALL3.TXT passe d'environ 3,5 à 0,3 seconde. Le panneau des commandes n'est plus remesuré à chaque début et fin de TX. Hors FT8 et FT4, environ 50 Mo sont libérés.

Ces fonctions ont été testées sur un PC, pas encore sur l'air. Si vous les utilisez, dites-nous comment cela s'est passé.

# Nouveautés de la 1.11.0

La 1.11.0 met de l'ordre dans l'interface (un seul menu ☰ dans toutes les vues, les mêmes commandes dans toutes les vues, des info-bulles dans les menus), reprend de JTDX la mise en évidence et une importation des paramètres beaucoup plus complète, rend sûres les mises à jour automatiques et le nettoyage des fichiers enregistrés, et ajoute le rotor sur les points chauds, KiwiSDR et SpyServer, ainsi que des fenêtres de texte pour le cluster et les avions. Tant qu'une nouvelle fonction est désactivée, décodages, fichiers et écran restent comme avant.

## Comment passer à la 1.11.0 (à lire d'abord)

- **Si vous avez la 1.9.0 ou la 1.10.0, vous devez installer la 1.19.0 une fois à la main.** Ces versions ne voient pas le nouveau paquet de mise à jour (`.nbmpkg2`). Téléchargez l'installateur sur la page des versions (releases) de NBMODES-IC8TEM sur GitHub : **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) pour Windows 64 bits, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) pour Windows 32 bits, du même type que celui que vous aviez. Installez-le par-dessus l'ancienne version : les paramètres et le journal sont conservés.
- **Ensuite, les mises à jour sont automatiques, avec confirmation** : NBMODES télécharge et vérifie la nouvelle version tout seul, puis demande «**Install now?**» (Installer maintenant ?) et n'installe que quand la station est au repos (voir «Mises à jour automatiques» dans le chapitre **Outils de contrôle**).
- Le nouveau nom du paquet protège ceux qui utilisent la version 32 bits : avant, ils risquaient de prendre le paquet 64 bits, et NBMODES ne démarrait plus.

## Un seul menu ☰ et des info-bulles dans les menus

- **Un seul menu dans toutes les vues.** Dans les vues normale et JTDX, la barre bleue du haut n'a plus que **☰ Menu** (les mots Fichier, Voir, Décodage… n'y sont plus) ; dans les vues compacte et MSHV il y a le bouton **☰** habituel. **Ctrl+Maj+M** l'ouvre dans toutes les vues. En haut se trouve **Automation** (automatisation : Multi Answer, Chasse W&P+, Wait and Pounce, Réponse aux CQ, DXpedition Fox/Hound, Locators et DXCC) ; en dessous, Fichier, Voir, Décodage, Accessoires, Outils, Profils et Aide comme avant. Les éléments d'Automation restent aussi dans Accessoires. Dans ce manuel «Fichier › …» veut dire «☰ › Fichier › …». Les raccourcis clavier ne changent pas.
- **Menu tooltips** (info-bulles des menus) : si vous arrêtez la souris sur un élément de menu, vous voyez ce qu'il fait, s'il vous fait émettre et pourquoi il est grisé. Vous les désactivez avec **☰ › Voir › Menu tooltips** (activées par défaut).
- Dans les fenêtres à onglets, les noms des onglets ne sont plus coupés.

## Les vues : les mêmes commandes partout

- **Une commande est la même dans toutes les vues** : Auto Seq, CQ seulement, F Tol, «Tx CQ» et Bloquer fréq. Tx (appelée **Tx/Rx Split** dans la vue JTDX) fonctionnent de la même façon dans toutes les vues, et les copies sont grisées quand la vraie commande est grisée. Si une vue ne montre pas une commande activée, elle le signale : «⚠ Active, not shown here: …» (actif, non affiché ici).
- **Profil, Mode et Bande dans la barre bleue** : la pastille du profil (avec «+» pour créer un nouveau profil) est dans la barre bleue du haut, juste après le titre et avant ☰ Menu. Si la barre bleue est trop étroite (fenêtres de moins de 900 pixels environ), le profil laisse la place à un bouton avec son nom en bas ; dans les vues compacte et MSHV le bouton est dans la bande du bas. Les rangées Mode et Bande peuvent être masquées avec **Voir › Show the Mode and Band rows** (afficher les rangées Mode et Bande), ou avec **Paramètres › Divers › Mode and Band rows:** (rangées Mode et Bande : **Automatique** / **Always shown**, toujours affichées / **Always hidden**, toujours masquées). Avec **Automatique** (par défaut) elles sont masquées quand la fenêtre fait moins de 1100 pixels de large ; quand elles sont masquées, les listes déroulantes **Mode** et **Bande** apparaissent dans la barre bleue, avec les mêmes modes et bandes que les boutons.
- **Vue normale dans les petites fenêtres** : en dessous d'environ 1440×900 la colonne État se replie dans un bouton **État** ; en dessous de 1100 pixels les fenêtres des décodages s'élargissent.
- **Vue compacte** : avec Multi Answer désactivé il y a le cadre **Commands** (commandes) avec les commandes de la carte, et sous les boutons toujours **Vol RX**, **Vol TX** et **Bloquer fréq. Tx**.
- **Vue JTDX** : le séparateur entre les décodages et la partie droite se déplace et reste enregistré ; la carte Fox est affichée en entier en 1024×768.
- **Vue JTDX à trois colonnes** : sur les écrans de 15" (1366×768, 1280×720), Activité de la bande, Fréquence Rx et les commandes sont côte à côte. **JTDX view, two columns** (vue JTDX, deux colonnes) est le deuxième choix dans **☰ › Voir › Disposition de la fenêtre principale** : les décodages côte à côte sur toute la largeur et les commandes dans une bande en dessous. Jusqu'à 1366 pixels la carte Multi Answer est plus compacte.
- **Fenêtre maximisée au premier démarrage** : la première fois, la fenêtre principale s'ouvre maximisée ; ensuite elle se rouvre comme elle était à la fermeture.
- **Vue MSHV** : quand la place manque, c'est d'abord le spectre qui cède, si bien que décodages et commandes restent entiers ; en passant en MSK144 les commandes ne sautent plus hors de leur place.
- **Spectre plus étroit** : sur les écrans 4:3 le waterfall descend à 0-3000 Hz sur 1024 pixels, l'en-tête passe à la ligne et il y a le champ **Scale** (échelle) comme dans JTDX.
- **Spectre audio de 0 à 3000 Hz** par défaut : à la première ouverture le spectre montre 0-3000 Hz et **Début** reste toujours visible dans l'en-tête. Le **décodage**, lui, va toujours au moins jusqu'à 4000 Hz : les signaux au-dessus de 3000 Hz sont décodés même si vous ne les voyez pas dans le spectre.
- **Affichage MS dans une fenêtre séparée**, plus petite d'un tiers, avec la même taille de texte.
- **Molette seulement après un clic** : Vol RX, Vol TX, AGC et Puissance ne changent avec la molette qu'après un clic sur le curseur, pour ne pas les modifier par erreur quand la souris passe dessus.

Voir le chapitre **La fenêtre principale**.

## Fox, Hound, SuperFox et SuperHound dans toutes les vues

Sous-menu **DXpedition (Fox/Hound)** dans **☰ › Automation** et dans **☰ › Décodage › Mode**, avec un seul choix coché (Désactivé, Hound, SuperHound, Fox, SuperFox), plus «Hound automatique quand un Fox est entendu» et «Reconnaître le SuperFox en FT8 normal» ; un bouton rouge montre l'état. Avec Fox ou SuperFox, Multi Answer se désactive et revient avec le FT8 normal. En quittant le FT8, Fox et Hound se désactivent tout seuls, en même temps qu'Activer Tx.

## Filtres, Bypass, mise en évidence et lignes rouges

- **Bouton Bypass** dans l'en-tête de l'Activité de la bande, dans toutes les vues : il montre tout pendant un moment ; il n'est jamais actif en même temps que Filtres et CQ/73.
- **Le même bloc d'écoute dans toutes les vues** : Profondeur, NB2, ZAP, AGCc, Filtres, Bypass, CQ/73 et **More…** (plus…), avec le menu **☰ › Décodage** rangé dans les mêmes groupes (**Signal cleaning**, nettoyage du signal ; **Lines to show**, lignes à afficher ; Diffusion météoritique). Aucune option n'a été supprimée.
- **Highlight callsigns, grids and countries** (mettre en évidence indicatifs, carrés et pays) comme dans JTDX : les lignes que vous cherchez en capitales italiques, dans la couleur que vous choisissez, sans rien masquer. Dans la vue JTDX les trois rangées «indicatifs / carrés / pays» mettent maintenant en évidence au lieu de masquer.
- **Qui vous appelle est toujours en rouge** : fond rouge et texte noir dans toutes les vues et toutes les fenêtres.
- **Champs des filtres sans limite de longueur**, et le nom court du pays fonctionne aussi dans les filtres DXCC («Germany»).
- Le filtre «CQ/73» agit aussi dans la vue SWL et sur les lignes AP confirmées.

Voir le chapitre **Couleurs, notifications et filtres**.

## Importation plus complète depuis JTDX

**☰ › Fichier › Importer les paramètres de WSJT-X / JTDX / MSHV…** reprend maintenant de JTDX les deux jeux de couleurs (clair et sombre), les filtres de messages, les listes Recherchés, les alertes et le locator jusqu'à 8 caractères ; avec l'audio TCI il active aussi l'audio TX par TCI. Il reprend aussi les pays Recherchés (entités WAE comprises), les filtres de JTDX qui masquent des indicatifs ou des pays (s'ils étaient activés dans JTDX), **Hide partially transmitted messages** (masquer les messages émis en partie) et le nombre de passes FT8. Les mots de passe et les jetons ne sont jamais repris. Voir le chapitre **Installation et premier démarrage**.

## Décodage

- **Indicatifs composés** : une mémoire supplémentaire dans le décodeur FT8 multithread, activée par défaut, trouve plus de lignes avec des indicatifs composés ou «< >».
- **Front end JTDX rc9** et **WSJT-X b8 en plus** : deux options expérimentales du décodeur FT8, désactivées par défaut.
- **MSK144** : un ping n'est décodé qu'une seule fois, plus de lignes en double.
- **Recherche du locator** (bouton Rechercher, Ctrl+L, double-clic) aussi au-delà d'un million de lignes de CALL3.TXT : avant, les indicatifs après OM6KDD n'étaient pas trouvés.
- **Décodage au moins jusqu'à 4000 Hz** : aussi pour la phase tardive et le deuxième canal SDR, qui s'arrêtaient avant à 3200 Hz.
- **Tx CQ grisé tout de suite** quand l'indicatif devient composé, aussi à la fermeture des Paramètres et au changement de sous-profil ; la fréquence du CQ ne peut être tapée qu'avec **Tx CQ** activé.
- **Deux NBMODES ouverts** : les décodages de la phase tardive ne se mélangent plus entre les deux copies.

## Radio et CAT

- **TX sur la même fréquence que le DX** : la nouvelle case **Allow TX on the same frequency as the DX** (autoriser la TX sur la fréquence du DX), dans *Paramètres › Général*, cadre **Comportement**, est **activée par défaut**, aussi pour ceux qui font la mise à jour. En FT8 et FT4 l'arrêt anti-QRM de WSJT-X disparaît : si vous appelez le DX sur sa propre fréquence et qu'il répond à quelqu'un d'autre, la TX continue. L'arrêt reste en Fox/Hound, en contest, avec la Chasse W&P+ et avec Multi Answer. Si vous voulez le comportement de WSJT-X et de JTDX, décochez-la. Demandé par IK0NHT.
- **Allumer et éteindre la radio** depuis le programme, comme dans JTDX : **☰ › Outils › Radio power** (alimentation de la radio), et deux cases dans **Paramètres › Radio**.
- **Split «Simuler» (Fake It)** : un VFO B resté d'un autre usage ne devient plus la fréquence d'émission ; la fréquence d'émission est vérifiée avant le PTT.
- **Sans CAT**, le programme repart de la dernière fréquence utilisée.
- **ALC** : la limite de Vol TX reste fixe et ne baisse plus avec les radios qui n'envoient l'ALC que sous la forme 0 ou 100 %.
- **Double-clic sur un spot avec Activer Tx activé** : la bande change et Activer Tx se désactive, pour que l'ancien message ne parte pas sur la nouvelle bande.
- Sous Linux, la liste déroulante de la carte son est une liste normale avec une barre de défilement.
- **Radios en TCI** : si le programme SDR (ExpertSDR, Thetis…) ne répond plus alors que la connexion reste ouverte, ou si l'audio RX n'arrive plus, NBMODES s'en aperçoit, le signale dans la barre d'état et se reconnecte tout seul toutes les 5 secondes ; il n'émet pas tant que la connexion n'est pas revenue.
- **Un deuxième NBMODES sur la même radio** : si un autre NBMODES pilote déjà la même radio (même port COM ou même TCI), la deuxième copie démarre **sans CAT, en écoute seulement** : elle reçoit l'audio, ne pilote pas la radio et n'émet pas. Les paramètres ne changent pas.
- **CAT bloqué dans le pilote** : si la radio ne répond pas pendant 45 secondes, un avertissement vous dit quoi faire (débrancher le câble USB quelques secondes) ; NBMODES se reconnecte tout seul. Le lien **Détails** du cadre rouge montre les derniers messages de Hamlib, et l'erreur de Hamlib est écrite en une seule phrase.
- **Copie bloquée au démarrage** : si une copie de NBMODES est restée bloquée pendant sa fermeture, au démarrage vous pouvez la fermer et démarrer normalement.
- **Horloge corrigée toute seule** : si l'horloge du PC avance ou retarde, NBMODES la mesure avec le serveur NTP (ou, si aucun serveur ne répond, avec le DT moyen des décodages) et corrige jusqu'à 3 secondes en réception et en émission, sans toucher à l'horloge de Windows. Voir «Horloge et période» dans le chapitre **La fenêtre principale**.

## Journal

- Après chaque QSO enregistré, la barre d'état affiche «QSO with … logged (band mode)» (QSO avec … enregistré, bande et mode).
- Fréquence RX du journal calculée avec l'audio RX, et champ **TX Frequency** (fréquence TX) dans la fenêtre d'enregistrement du QSO : idées de PA1HD pour QO-100.
- La fenêtre du journal est mise à jour après chaque QSO.

## SDR, écoute large bande, cluster et avions

- **KiwiSDR** (I/Q et audio) et **SpyServer** : récepteurs en réseau, en réception seulement.
- Onglet **DX alerts** (alertes DX) dans l'écoute large bande HF : une ligne pour chaque DX à appeler, avec les bandes et les modes où il est entendu.
- **Double écoute SDR + radio** avec des compteurs corrects et un frein pour les récepteurs lointains.
- **ExtIO de la même architecture que le programme** : NBMODES 64 bits (x64) charge les DLL ExtIO 64 bits, NBMODES 32 bits (x86) charge les DLL ExtIO 32 bits (presque toutes celles faites pour HDSDR). Une DLL de la mauvaise architecture donne un message clair : installez le NBMODES de la même architecture que la DLL.
- Fenêtre **Telnet cluster** avec le texte du serveur, et fenêtre **Aircraft data** (données des avions) avec chaque échange avec airplanes.live, VHF e Superiori et OpenSky.
- Deuxième canal et canaux larges dans un thread séparé : environ un quart de CPU en moins avec quatre canaux ou plus.

## Le rotor et la fenêtre «Station»

- **☰ › Outils › Station (rotator, power, SWR)…** (station : rotor, puissance, ROS) : le rotor (tourner, arrêter, vers le DX, long path) et la mesure de puissance lue sur la radio dans une seule fenêtre.
- **Rotor sur les points chauds A/B** dans les modes meteor scatter, avec le côté choisi au début du sked.

## Macros comme dans MSHV

Les macros Tx1–Tx7 comme dans MSHV, aussi pour MSK144, FT8, FT4, Q65 et JT65, sont dans l'onglet **Macros TX** des Paramètres ; **☰ › Outils › MS macros (as MSHV)…** (macros MS comme MSHV) ouvre cet onglet. Les macros par défaut donnent les mêmes messages qu'avant.

## Mémoire sur les PC avec peu de RAM

- **Waterfall et carte graphique** : avec certaines cartes graphiques, le waterfall dessiné par le GPU prenait de plus en plus de mémoire. Maintenant NBMODES s'en aperçoit, passe le dessin au processeur et le signale dans la barre d'état. Avec **☰ › Voir › Apparence › Affichage du waterfall et du spectre › Automatique (GPU si adapté)** il réessaie le GPU après 7 jours ; avec **Toujours avec le GPU** il reste sur le GPU.
- **Historique des panneaux** : sur les PC avec 4 Go de RAM ou moins, les panneaux des décodages gardent les 1000 dernières lignes (2000 jusqu'à la 1.13 ; dans la version 32 bits avec plus de 4 Go, elles sont 2000), pour que la mémoire n'augmente pas pendant les longues sessions.
- **CALL3.TXT plus rapide** : il est lu en une fraction de seconde, la phase tardive n'en garde pas une deuxième copie en mémoire, et le fichier est enregistré au plus une fois par heure et à la fermeture.

## Fermeture, blocages et journaux

- **Plus de blocage à la fermeture** : NBMODES attend la radio 10 secondes au plus et écrit CALL3.TXT en arrière-plan ; il se ferme même si la radio ou une connexion ne répond pas.
- **Avertissement de blocage** : si NBMODES reste figé pendant 60 secondes, une fenêtre «NBMODES is not responding» (NBMODES ne répond pas) le signale et prépare sur le Bureau un fichier zip d'assistance à envoyer à IC8TEM. Vous pouvez choisir **Wait** (attendre) ou **Fermer**.
- **«Preparing the callsign list…»** (préparation de la liste des indicatifs…) : cette ligne apparaît dans la barre d'état pendant que NBMODES relit la liste des indicatifs, pour qu'il ne semble pas figé.
- **Journaux détaillés** : les 30 derniers jours sont gardés, puis ils sont effacés tout seuls.

## Mises à jour et fichiers enregistrés plus sûrs

- **Mises à jour avec confirmation** : seulement les versions officielles, aucun jeton à créer, jamais pendant une émission, une seule copie téléchargée, une copie de sauvegarde avant l'installation et un retour à la version précédente si quelque chose se passe mal.
- **Nettoyage des fichiers enregistrés** : «Supprimer les fichiers enregistrés après 30 jours» et «Conserver les fichiers WAV enregistrés» n'effacent que les fichiers qui portent les noms que leur donne le programme ; avant, la première option effaçait tout ce qui était ancien dans le dossier.
- **Vérification des mises à jour une fois par jour au plus** : NBMODES n'interroge pas GitHub à chaque démarrage ; **Vérifier maintenant** vérifie toujours tout de suite.
- **Écran de démarrage** : si vous avez coché **Do not show this again** (ne plus afficher), il réapparaît une fois à chaque nouvelle version ; maintenant la case prend toujours le clic.

## Derniers ajouts de la 1.11.0

- **Sur les PC qui n'arrivent pas à suivre** (point 490) : le premier décodage va jusqu'à 3000 Hz au lieu de 4000, puis on réduit les passes et la sensibilité ; quand le PC a de nouveau de la marge, il revient tout seul à 4000 Hz. Voir la section **PC lents : réduction des candidats**.
- **Vue JTDX** (point 500) : sous **Rechercher** et **Ajouter** vous lisez l'azimut et la distance du DX (**Az** et **km** ; dans les modes MS aussi **HOT** et **El**), comme dans JTDX. Les boutons Tx1–Tx6 se lisent avec une fenêtre étroite, et la fenêtre détachée **État et décodage** s'ouvre à côté de la fenêtre principale.
- **Vue compacte : «Qui me reçoit»** (point 503) : avec Multi Answer désactivé, sa carte montre **Qui me reçoit**, les dernières stations qui vous ont reçu d'après PSK Reporter (indicatif, dB, distance, il y a combien de minutes) ; «récent/lointain» change l'ordre et ⧉ ouvre la liste complète, qui se trouve aussi dans **Fenêtres › Stations qui me reçoivent (PSK Reporter)**.
- **Plus de mises en évidence rouges et bleues** (point 502) : les mises en évidence rouge (indicatif du DX) et bleue (locator du DX) héritées de WSJT-X Improved sont supprimées dans toutes les vues ; les deux cases ont disparu des Paramètres.
- **Multi Answer** (point 499) : une station prise dans la file qui ne répond jamais est abandonnée après 3 appels ; une qui a déjà répondu suit le réglage «Essais par slot avant de l'abandonner». Si elle rappelle, elle retourne dans la file. Si vous changez de bande avec le bouton de la radio, Multi Answer et la Chasse W&P+ s'arrêtent.
- **FT-847** (point 504) : cochez **Lire et afficher PWR et ROS** (Paramètres › Radio) et réglez la touche METER de la radio sur PO : en TX NBMODES affiche la puissance comme JTDX (watts indicatifs). La puissance du FT-847 ne se règle pas par CAT : à la place du curseur **Puissance** il y a le texte «Puissance : sur la radio».
- **Port CAT** (point 499) : si le port COM du CAT disparaît, NBMODES se reconnecte tout seul quand il revient (la TX reste désactivée). Un mode de radio erroné est corrigé par NBMODES (point 497). **Test CAT** dans une copie en écoute seulement reste rouge («Radio déjà utilisée») (point 491).
- **Aide et premier démarrage** (point 491) : **Aide › Afficher à nouveau l'écran de démarrage** ; au premier démarrage d'une nouvelle version, une petite fenêtre avec les nouveautés et le bouton **Ouvrir le manuel** apparaît, une seule fois ; le deuxième affichage MS a ses propres réglages ; l'importation de JTDX reprend aussi l'allumage et l'extinction de la radio (RigPower) ; le zip d'assistance s'appelle `NBMODES-support-…zip`.
- **Bloqué pendant l'émission** (point 494) : si NBMODES reste bloqué plus de 15 secondes pendant l'émission, il libère tout seul le PTT et l'audio et désactive **Activer Tx** : l'émission ne repart pas tant que vous ne la réactivez pas.
- **Disque** (point 494) : les journaux détaillés ne dépassent pas 200 Mo au total ; avec moins de 500 Mo libres sur le disque, NBMODES supprime les fichiers WAV enregistrés qui datent de plus d'un jour (jamais ceux du dernier jour).
- **Audio et veille** (point 495) : si l'audio s'arrête, un avertissement apparaît après 5 secondes et un nouvel essai a lieu ; après une veille, NBMODES désactive **Activer Tx** et reconnecte radio et audio (une correction de l'horloge n'est pas une veille) ; si le port UDP est déjà pris, une fenêtre propose de nouveaux ports ou en cherche d'autres.
- **Auto-réparation** (point 496) : un décodeur qui se ferme redémarre tout seul ; un journal ADIF verrouillé : fichier de secours et nouvel essai ; les fenêtres hors de l'écran reviennent à l'écran. Si l'antivirus met en quarantaine le décodeur ou l'une de ses DLL, NBMODES ne se ferme pas : un avertissement dit quel fichier manque et comment le restaurer (ou réinstaller), avec le bouton **Réessayer** ; tant qu'il manque, un texte rouge fixe vous le rappelle, et un clic dessus rouvre l'avertissement.
- **Mémoire, ALL.TXT, doublons, .ini** (points 497 et 499) : la version 32 bits avec peu de mémoire en libère un peu et prévient une fois ; ALL.TXT est un fichier par mois ; un QSO en double est enregistré quand même, avec un avertissement ; un .ini de paramètres endommagé est remplacé tout seul par la copie de sécurité.
- **Tests (`--test-mode`)** (point 492) : NBMODES ne télécharge rien sur Internet (CALL3, LoTW, cty.dat, Hamlib, échantillons, calendrier des DXpéditions). Les locators appris vont dans `CALL3-in-attesa.txt` et dans CALL3.TXT à la fermeture ; un CALL3.TXT avec des blocs en double à la fin se nettoie tout seul sans perdre d'entrées ; les entrées manuelles, fixes et du cluster ne changent plus avec les spots.

### Utiliser JTAlert avec NBMODES-IC8TEM

JTAlert ne connaît pas encore NBMODES-IC8TEM par son nom : au démarrage il cherche WSJT-X (`wsjtx.exe`) et prend le port UDP dans ses paramètres. Lancez donc WSJT-X une fois, avant NBMODES.

1. Dans WSJT-X, sous Paramètres › Rapports (Reporting), notez l'adresse et le port du «UDP Server» (en général `127.0.0.1` et `2237`) ; laissez «Accept UDP requests» activé.
2. Dans NBMODES, dans le même onglet, saisissez **la même adresse et le même port**, avec «Accept UDP requests» et «Identify as WSJT-X over UDP» activés. Fermez NBMODES.
3. Lancez WSJT-X, puis JTAlert ; attendez qu'il se connecte.
4. Fermez WSJT-X ; **laissez JTAlert en marche**.
5. Ouvrez NBMODES : après quelques secondes JTAlert reçoit les décodages, les alertes et les QSO enregistrés, et un double-clic sur un indicatif dans JTAlert y répond dans NBMODES.

Ne faites jamais tourner WSJT-X et NBMODES ensemble sur le même port UDP ou la même radio. Le port doit être le même dans les deux et JTAlert ne le lit qu'au démarrage : si vous le changez, fermez tout et recommencez. Si vous relancez JTAlert, répétez les étapes 3 à 5. Laissez «Identify as WSJT-X over UDP» activé. Avec `--rig-name`, utilisez le même nom pour les deux. JTAlert 2.100 et les versions suivantes ne fonctionnent pas sous Windows 7 ou 8.

## Merci

Merci aux auteurs des idées des filtres **NB2** (NR0V, LZ2HV, DL2FW) et **ZAP** (K1JT et le WSJT Development Group), à PA1HD pour les idées QO-100 et aux testeurs qui ont essayé cette version : IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY et les autres. Voir aussi le chapitre **Remerciements**.

# Nouveautés de la 1.5.0

- **Vue MSHV** (*Voir › Disposition de la fenêtre principale › Vue MSHV*) : une seule fenêtre comme MSHV, avec l'affichage MS à l'intérieur (période en cours et précédente, Tonalité/Contraste, 2D/1D, D1/D2, Vitesse, Début et Bande, Enregistrer 1/Enregistrer 2, ZAP, NB2), Activité de la bande et Fréquence Rx côte à côte. Le même menu ramène à la vue normale ou compacte.
- **Icom LAN** : nouvelle radio «Icom LAN» dans *Paramètres › Radio* : CAT, PTT et audio à 48 kHz par le câble réseau, sans carte son ni câble USB ; utilisateur et mot de passe dans le trousseau du système, modèle reconnu tout seul. *Pas encore testé avec une vraie radio.*
- **Une seule fenêtre Filtres** : l'onglet Filtres de WSJT-X fait maintenant partie de la fenêtre Filtres de NBMODES ; les mots-clés et les indicatifs à masquer sont dans un seul champ.
- **Meteor scatter** : le «Graphique rapide» s'appelle maintenant *Voir › Affichage meteor scatter* ; l'affichage n'agrandit plus le ping sélectionné, il a un curseur «Niveau de la ligne blanche» (±20 dB) et n'a plus le volet «Décodages des pings». En MSK144/FSK441 le bouton TX affiche «TX 1st/odd» / «TX 2nd/even». Le décodage d'un clic sur l'affichage tourne à part et ne bloque plus la fenêtre.
- **MSK144** : chaque ping part tout de suite vers les deux décodeurs, de WSJT-X et de MSHV, et apparaît tout de suite dans l'Activité de la bande ; dans les modes meteor scatter aucun filtre n'enlève de lignes ; «Automatique» utilise toujours les deux décodeurs.
- **Nouveau chat KST** : salle dans une liste déroulante, filtres par distance, «Pour moi», «Seulement QRV dans ce mode», «Masquer les contactés» ; messages dans un tableau compact et boutons pour l'indicatif DX, Sked ?, QRV ici, rotor, aircraft scatter.
- **Décodages comme JTDX 2.2.160** : couleurs par défaut reprises de JTDX ; sur les lignes CQ/73 le fond s'arrête au point ; sur les lignes colorées le texte est noir sur les fonds clairs et blanc sur les fonds sombres, aussi après un changement de thème. Quand une période ne montre aucune ligne, sa ligne grise ne reste pas : la ligne de la période suivante la remplace.
- **Menus** : «FT8 Activity» sans le jour ; «Compensation AGC FT8» juste sous «Réduire les faux décodages» ; les deux benchmarks dans *Outils › Tests et comparaisons* ; noms des thèmes traduits.
- **Journal détaillé** : le fichier ne garde que le dernier jour, le reste va dans l'archive (*Fichier › Journal détaillé*).
- **EME et banc d'essai** : Doppler comparé avec MSHV-IC8TEM et avec un calcul indépendant (NBMODES est juste jusqu'à 10 GHz) ; Q65-60D et Echo testés avec des signaux simulés ; comparaison LDPC(128,90) et LDPC(174,91) dans `docs/LDPC-128-90-vs-174-91.md`.
- **Linux** : seul le paquet x86_64 reste.

# Nouveautés des 1.4.1 et 1.4.2

- **Décodages style JTDX** : le DT positif et le négatif sont dans la même colonne ; le caractère avec le point LoTW vient juste après la ligne grise de la période ; puis le pays et la marque a priori (a1…a9, (L)). Une nouveauté (DXCC, carré, préfixe, indicatif) colore le fond de toute la ligne, en gras.
- **Vue compacte** : fréquence, horloge et «TX 00/30» seulement dans la bande du haut ; les six grands boutons dans une grille 2×3 ; Tx1–Tx6 étroits avec Vol RX, AGC, Vol TX et niveau en colonne à leur droite ; un bouton **Filtres** à côté de «TX 00/30» (clic = filtres activés/désactivés, vert = activés ; clic droit = fenêtre des filtres).
- **Vue normale** : quand il n'y a pas de place à côté des grands boutons, les volumes vont en colonne à droite de Tx1–Tx6. Grands boutons plus petits (10 pt) et marges latérales plus étroites.
- **Thème «Mauve»** dans *Voir › Thème*.
- **FT8 comme dans JTDX 2.2.160** : compensation AGC (*Décodage › Compensation AGC FT8*, désactivée par défaut : ne l'activez qu'avec l'AGC de la radio activé) et DT center automatique.
- **Multi Answer** : avec plus de RR73 que de slots, seuls sont enregistrés les QSO dont le RR73 part vraiment à l'antenne.
- **CALL3.TXT** : un seul fichier avec 1 324 009 indicatifs (sources téléchargées, locators fixes des journaux d'IC8TEM, vhf.csv, call3 de JTDX) et le cluster **DM4X**, qui corrige les locators déclarés par les stations.
- **FT8 Activity** : jour et heure en UTC, extrait ADIF à envoyer en fin de soirée ou à la fermeture, locator issu de la comparaison de plusieurs sources (voir le chapitre FT8 Activity).
- **Écoute large bande** : le champ Fréquences accepte aussi «7.074.000», «14074 kHz», «28.074FT4» et dit ce qu'il n'a pas compris.
- **EME** : Tx Shift jusqu'à ±999,999 MHz par pas de 1 kHz, avec la vraie fréquence d'émission.
- **Linux** : paquets pour Arch Linux ARM (aarch64) et Arch/Manjaro/EndeavourOS (x86_64), installateur (`sudo pacman -U …`) ou archive à utiliser sans installer (`./nbmodes.sh`).

# Installation et premier démarrage

## Installer

1. Lancez l'installateur `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (Windows 64 bits) ou `…-windows-x86-setup.exe` (Windows 32 bits) et suivez les étapes. NBMODES s'installe à côté de WSJT-X et de JTDX sans les toucher : dossiers, paramètres et journaux sont séparés. Si vous avez la 1.9.0 ou la 1.10.0, lisez «Comment passer à la 1.11.0».
2. L'installateur ne contient pas l'API SDRplay ni la DLL Icom pour ExtIO : si vous en avez besoin, téléchargez-les sur les sites des fabricants.
3. Au premier démarrage s'exécute le **test de réception automatique** : il vérifie l'audio, le CAT, le décodeur sur des fichiers WAV de test, les dossiers et le réseau, et écrit le résultat dans le journal détaillé (lignes `COLLAUDO`). Il n'émet jamais.

## L'écran de démarrage et la fenêtre principale au premier démarrage

Pendant que NBMODES démarre, l'**écran de démarrage** apparaît. Si vous cochez **Do not show this again** (ne plus afficher), vous ne le voyez plus, mais depuis la 1.11.0 il réapparaît **une fois à chaque nouvelle version**. Au premier démarrage la fenêtre principale s'ouvre **maximisée** ; ensuite elle se rouvre comme elle était à la fermeture.

## Premier démarrage guidé

Au premier démarrage une fenêtre propose, étape par étape, de :

- **importer les paramètres** de WSJT-X, JTDX ou MSHV (**Fichier › Importer les paramètres de WSJT-X / JTDX / MSHV…**). Les fichiers des autres programmes sont seulement lus : vous voyez un aperçu et les paramètres s'appliquent quand vous appuyez sur OK. De JTDX il reprend aussi les couleurs (claires et sombres), les filtres de messages, les listes Recherchés, les alertes et le locator jusqu'à 8 caractères, les pays Recherchés (aussi les entités WAE, comme IT9 Sicile), les filtres de JTDX qui masquent des indicatifs ou des pays (seulement s'ils étaient activés dans JTDX : les indicatifs vont dans l'Ignore List, les pays dans les filtres DXCC), **Hide partially transmitted messages** (masquer les messages émis en partie) et le nombre de passes FT8 ; les mots de passe et les jetons ne sont jamais repris ;
- **importer le journal** de QLog, Log4OM, CQRLOG ou d'un fichier ADIF (**Fichier › Journal › Importer des QSO**). Le journal d'origine n'est jamais modifié ;
- vérifier **indicatif, locator et carte son**. Si la carte son manque, un avertissement le signale tout de suite.

Pour tout refaire depuis le début, utilisez **Fichier › Reconfiguration guidée…**, qui reprend les mêmes étapes.

## Profils de station

Si vous utilisez plusieurs radios ou stations, chaque configuration WSJT-X est un **profil**. Le menu **☰ › Profils** les liste : le profil actif est coché, les autres s'activent d'un clic (radio, audio et tous les paramètres du profil changent ensemble).

Les **sous-profils par indicatif** sont autre chose : ils ne changent que l'indicatif et le locator (par exemple IC8TEM à la maison et IC8TEM/P en portable), et les décodages restent. Dans les vues normale et JTDX vous les choisissez avec la **pastille du profil** dans la barre bleue du haut, juste après le titre : son menu liste les profils (la coche est sur le profil actif) avec **New profile…** (nouveau profil), **Edit this profile…** (modifier ce profil) et **Delete this profile…** (supprimer ce profil), et le **«+»** à côté en crée un nouveau. Si la barre bleue est trop étroite (fenêtre de moins de 900 pixels environ), la pastille laisse la place à un bouton avec le nom du profil en bas ; dans les vues compacte et MSHV le bouton est dans la bande du bas. Le changement est refusé pendant que vous émettez ou que vous avez un QSO à moitié fait.

# La fenêtre principale

## Les zones de la fenêtre

- **Activité de la bande** (à gauche) : tous les décodages de la période.
- **Fréquence Rx** : les lignes de votre fréquence de réception et du QSO en cours.
- **Carte des commandes** : messages Tx1–Tx6, fréquence, horloge, grands boutons (Activer Tx, Arrêter Tx, Moniteur, Accord), volumes RX et TX.
- **Colonne de droite** : les cartes repliables **État**, **Files et listes**, **Décodage**, FT8 Activity et Filtres. Faites glisser la bande sur le bord pour l'élargir ou la rétrécir ; double-clic pour revenir à la largeur automatique.
- **Pastilles des modes et des bandes** : en haut ou à droite en colonne (**Voir › Bandes et modes à droite**). Avec **Voir › Boutons des modes et des bandes…** vous choisissez quelles pastilles afficher. Si les rangées n'entrent pas, ou avec **Voir › Show the Mode and Band rows** (afficher les rangées Mode et Bande) désactivé, **Mode** et **Bande** deviennent des listes déroulantes dans la barre bleue du haut (*Paramètres › Divers › Mode and Band rows:* Automatique / Always shown / Always hidden, c'est-à-dire automatique, toujours affichées, toujours masquées ; Automatique masque les rangées quand la fenêtre fait moins de 1100 pixels de large).
- **Spectre** : par défaut il montre 0-3000 Hz ; le décodage va quand même au moins jusqu'à 4000 Hz (aussi la phase tardive et le deuxième canal SDR ; la limite basse suit **Début**).

## Disposition automatique et petits écrans

**Voir › Disposition de la fenêtre principale** propose trois choix :

- **Automatique** : NBMODES choisit la disposition selon la largeur et la hauteur de la fenêtre ;
- **Activité de la bande sur toute la hauteur** : décodages à gauche sur toute la hauteur, commandes à droite ;
- **Classique** : la disposition de WSJT-X.

Dans le même menu, partie des vues, vous choisissez la vue : **Vue normale**, **Vue compacte**, **Vue MSHV** ou **Vue JTDX**. Depuis la 1.11.0 les commandes sont les mêmes dans toutes les vues ; une commande activée mais absente de la vue est signalée par «⚠ Active, not shown here: …» (actif, non affiché ici).

La **Vue JTDX** est comme dans JTDX : Activité de la bande à gauche sur toute la hauteur, les commandes au-dessus et au-dessous de Fréquence Rx, avec des boutons étroits. Depuis la 1.12.0, les formes à trois et à deux colonnes n'existent plus.

Si la disposition choisie n'entre pas dans la fenêtre, NBMODES utilise la plus proche qui entre et l'écrit dans le journal (ligne «Disposizione finestra»).

### Vue compacte (deux NBMODES côte à côte)

**Voir › Vue compacte** (Ctrl+Maj+P) sert à garder deux NBMODES l'un à côté de l'autre sur un écran 1920×1080, par exemple un par radio. À la place de la barre de menus et des pastilles il y a une seule ligne :

- **☰** ouvre le menu, le même que dans toutes les vues (aussi avec Ctrl+Maj+M), avec **Automation** en haut ;
- le **nom de l'instance** (celui donné avec `-r`, par exemple `nbmodes.exe -r "IC-9700"`) dans sa couleur ; la couleur est aussi le bord supérieur de la ligne et se change avec **Voir › Couleur de l'instance…** ;
- les listes déroulantes **Bande** et **Mode**, puis fréquence, heure UTC, période TX, niveau audio et état du CAT.

L'Activité de la bande prend toute la hauteur à gauche ; à droite restent Fréquence Rx, la carte des commandes et dessous **Multi Answer** (désactivé : une petite carte avec **Activer**) ; avec Multi Answer désactivé il y a le cadre **Commands** (commandes) avec les commandes de la carte, et sous les boutons toujours **Vol RX**, **Vol TX** et **Bloquer fréq. Tx**. Les cartes État, Files et listes et Décodage, la légende et les pastilles disparaissent. En WSPR la colonne des cartes reste. Appuyez de nouveau sur Ctrl+Maj+P pour revenir à la fenêtre complète.

Sur les écrans plus petits que 1600×900, **Paramètres › Général › Écran** propose l'élément **Petit écran** : boutons et champs plus fins et police MS Shell Dlg 2 en 8 points. Avec **Automatique** le programme décide au démarrage.

## Carte État

La carte **État** montre dans une grille : radio et CAT, TX, puissance et ROS, activité en cours, dernière émission, Doppler, réseau, audio, usage de la RAM et du CPU. Si la radio ne répond pas, si l'audio manque plus de 10 secondes ou si le CAT perd des réponses, l'avertissement apparaît ici et non dans une fenêtre surgissante.

## Horloge et période

- La grande **horloge UTC** montre l'heure du PC. L'écart avec le serveur NTP («NTP +0.03 s», par défaut `pool.ntp.org`, à changer avec le bouton droit) est dans la bande en bas à droite et devient rouge au-delà de ±0,5 s.
- **Correction automatique de l'horloge** (depuis la 1.11.0) : NBMODES mesure l'horloge avec le serveur NTP (ou, si aucun serveur n'a répondu depuis plus de 30 minutes, avec le DT moyen des décodages FT8/FT4) et **la corrige tout seul** jusqu'à ±3 s, d'un pas par période, jamais pendant que vous émettez ou faites un accord. Il ne décale que ses propres périodes (réception, émission, heure UTC des décodages) ; l'horloge de Windows n'est pas touchée. La correction n'est pas enregistrée. Une petite fenêtre en haut à droite de la fenêtre principale avertit sans rien bloquer, par exemple «⚠ Horloge en avance de 0.72 s (NTP)», avec les boutons **Correct … s** (corriger … s) et **Remove correction** (retirer la correction) et la case **Corriger automatiquement**. Si l'horloge est décalée de plus de 3 s, elle vous dit de régler l'heure de Windows (*Paramètres › Date et heure › Synchroniser maintenant*).
- **Clic droit sur l'écart NTP** dans la bande du bas : **Corriger automatiquement** (activé par défaut ; désactivé, NBMODES ne fait qu'avertir), **Remove correction (… s)** (retirer la correction) et **Serveur NTP...** pour choisir un autre serveur.
- La **barre de période** est verte dans votre période, grise en réception et rouge en émission.
- La case **TX 15/45** (ou 00/30) indique dans quelle moitié de la minute vous émettez.

## Fréquence : clics et molette

Sur la fréquence (QRG) vous pouvez :

- **cliquer à gauche sur un chiffre** pour le diminuer et **à droite** pour l'augmenter, comme dans JTDX ;
- utiliser la **molette** de la souris sans cliquer : sur un chiffre elle change ce chiffre, ailleurs elle déplace de ±1 kHz. La fréquence part vers la radio 150 ms après le dernier cran. En émission la molette ne fait rien.

# Paramètres

Ouvrez-les avec **Fichier › Paramètres...** ou **F2**. Si vous les ouvrez en réception, l'ouverture attend la fin de la période : vous ne perdez aucun décodage. Sur les petits écrans la fenêtre reste dans l'écran et chaque page défile.

> **La molette sur les champs.** Une case numérique ou une liste déroulante change de valeur avec la molette **seulement après un clic sur le champ**. Sans clic, la molette fait défiler la page : rien ne change par erreur.

## Radio (CAT)

- Choisissez radio, port et vitesse comme dans WSJT-X. Pour les radios SDR il y a le **TCI** (ExpertSDR, SunSDR et compatibles), avec l'audio RX et TX par TCI sans redémarrer.
- **Recherche CAT** : si vous ne savez pas quels réglages utiliser, la recherche automatique essaie port, vitesse, contrôle de flux et RTS. Elle n'émet jamais. Elle part aussi de la fenêtre d'erreur de la radio.
- **Split** : «Transceiver» ou «Simuler» (Fake It). Si ExpertSDR rallume le split tout seul, NBMODES l'éteint de nouveau.
- **Décalages des transverters** : dans **Paramètres › Fréquences**, pour chaque bande, avec des décalages RX et TX séparés (colonne *Offset TX* ; vide = comme RX).
- Si une bande est **refusée par la radio** (par exemple 144 MHz sur un appareil HF seulement), un avertissement apparaît tout de suite et la fréquence reste modifiable.
- **Erreurs CI-V isolées** (IC-7300 et similaires) : Hamlib réessaie trois fois avant de fermer le contrôle. Conseil : *CI-V Transceive* désactivé et aucun autre programme sur le même port CI-V.
- **Radio power** (alimentation de la radio) : **☰ › Outils › Radio power** allume et éteint la radio, comme dans JTDX (deux cases dans *Paramètres › Radio*).
- Avec le split **Simuler** (Fake It), un VFO B resté d'un autre usage n'est plus pris comme fréquence d'émission.
- **La radio ne répond pas** (depuis la 1.11.0) : le cadre rouge «Erreur de contrôle Trx» a les liens **Paramètres**, **Rechercher les réglages CAT…** et **Détails** (les derniers messages de Hamlib). Si la radio n'a pas répondu depuis 45 secondes (la connexion est bloquée dans le pilote de son port), un avertissement vous dit de débrancher le câble USB de la radio quelques secondes (ou d'éteindre et rallumer la radio) ; NBMODES se reconnecte tout seul toutes les 5 s, après la première minute toutes les 30 s, et l'émission reste désactivée jusqu'à ce que vous la réactiviez.
- **TCI** (depuis la 1.11.0) : si le programme SDR ne répond plus alors que la connexion reste ouverte, NBMODES redemande l'audio RX après 10 secondes et, après 20 secondes sans signe de vie, ferme la connexion et se reconnecte tout seul toutes les 5 secondes, jamais pendant une émission. Le cadre «TCI connection lost» (connexion TCI perdue) le signale ; rien n'est émis tant que la connexion n'est pas revenue.
- **Fermeture et copie bloquée** : à la fermeture NBMODES attend la radio 10 secondes au plus. Si au démarrage suivant une copie précédente est encore bloquée, le bouton **Close the stuck copy and start normally** (fermer la copie bloquée et démarrer normalement) la ferme.

### Plusieurs programmes sur la même radio

NBMODES offre un **serveur rigctld** (127.0.0.1:4532) et un **serveur TCI** (ws://127.0.0.1:41001) aux autres programmes : **Outils › Serveurs pour d'autres programmes**. C'est mieux qu'un répartiteur de port : si NBMODES voit sur son port CAT des réponses destinées à un autre programme, il vous le signale dans la carte État («CAT : réponses manquantes»).

**Deux NBMODES sur la même radio : écoute seulement** (depuis la 1.11.0). Si vous ouvrez un deuxième NBMODES avec la même radio (même port COM, ou même adresse, port et récepteur TCI), le cadre «Radio already in use» (radio déjà utilisée) apparaît et la deuxième copie démarre **sans CAT, en écoute seulement** : elle reçoit l'audio (avec l'audio TCI, même pas), ne pilote pas la radio et n'émet pas ; Activer Tx, Accord et CQ sont grisés. Vos paramètres ne sont pas modifiés : pour piloter la radio depuis là, fermez l'autre NBMODES et redémarrez celui-ci. Cela ne s'applique pas à rigctld, Omni-Rig, DX Lab, HRD et FLRig, qui partagent déjà la radio ; RX1 et RX2 de la même radio TCI ne se bloquent pas l'un l'autre.

## Audio

Comme dans WSJT-X. En plus, la carte État a un indicateur du niveau d'entrée et signale l'audio manquant. Les volumes **Vol RX** et **Vol TX** sont dans la rangée des grands boutons ; la valeur en dB peut être tapée à la main. **Vol RX**, **Vol TX**, AGC et Puissance ne changent avec la molette qu'après un clic sur le curseur.

## Général : séquence automatique

- **Watchdog TX** : minutes d'émission sans intervention après lesquelles l'émission s'arrête. La même valeur se trouve aussi dans la fenêtre principale.
- **Répétitions sans réponse** et **puis CQ** : après combien d'émissions du même message sans réponse la séquence automatique abandonne (4 par défaut, 0 = jamais). Avec *puis CQ* désactivé (par défaut) l'émission s'arrête (Activer Tx éteint, l'indicatif DX reste) ; avec *puis CQ* activé le DX est effacé et le programme revient au CQ. Valable avec *Auto Seq* activé, pas avec Multi Answer, Fox/Hound et les contests.
- **Allow TX on the same frequency as the DX** (autoriser la TX sur la fréquence du DX ; cadre **Comportement**, activée par défaut) : en FT8/FT4, si vous appelez le DX sur sa fréquence et qu'il répond à quelqu'un d'autre, la TX continue. Désactivée : la TX s'arrête, comme dans WSJT-X et JTDX. Fox/Hound, les contests, la Chasse W&P+ et Multi Answer gardent l'arrêt.
- **MS : abandonner après** : dans les QSO aléatoires en meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), avec Auto activé, après combien de minutes sans un ping de la station appelée le programme revient au CQ (10 par défaut, 0 = jamais).
- **Filtrage du journal** (sous les données de la station) : «Utiliser l'indicatif actuel» et «Filtrer le journal à partir de la date/heure». Ils garantissent que seuls les bons QSO comptent comme «déjà contactés».

## Journal et LoTW

Utilisateurs LoTW : un indicatif compte comme utilisateur LoTW s'il a téléchargé il y a moins de N jours **ou** après une date choisie. La marque LoTW en fin de ligne s'active dans **Voir › Apparence**.

# Décodage

## FT8 et FT4 en trois temps

NBMODES décode chaque période FT8 à trois moments :

1. **décodages anticipés** vers 11,8 et 13,5 s, pour voir tout de suite les signaux forts ;
2. **décodage final** vers 14,7 s, celui qui pilote la séquence automatique ;
3. **phase tardive** (*Décodage › Phase tardive FT8/FT4*) : pendant la période suivante, dans un processus séparé, le même audio est relu par le décodeur beta8 et par MSHV. Les lignes trouvées ainsi portent **(L)** dans la colonne des annotations et passent par un filtre contre les faux décodages (format, ALLCALL7/CALL3, indicatifs entendus dans la dernière heure).

La phase tardive est **automatique** : elle se désactive si le décodage final arrive en retard ou si le PC est à sa limite, et se réactive quand tout revient à l'heure. Les lignes `FASE TARDIVA` du journal disent ce qu'elle a fait. En test elle a donné environ 4 % de lignes en plus en FT8.

Les lignes tardives se cliquent comme les autres. Si une ligne tardive est une réponse pour vous et arrive **dans les 3 secondes** du début de la période (1,8 s en FT4), Multi Answer répond tout de suite dans cette période.

## PC lents : réduction des candidats

Si le décodage ne suit pas, NBMODES l'allège par étapes (**Décodage › Puissance du PC**) :

1. d'abord il réduit les candidats FT8 à 60 %, 40 % et 25 %, sans perdre de lignes ;
2. ensuite il baisse la sensibilité et les cycles, seulement si c'est encore nécessaire.

Avec **Réduction des candidats (FT8) : Automatique** il fait tout seul ; vous pouvez aussi la fixer ou la désactiver. Les lignes `NBM decode load level` du journal indiquent à quelle étape vous êtes.

## Dérive (à partir de 144 MHz)

En VHF et au-dessus, quand le DX (ou un signal près de votre fréquence RX) n'est pas décodé, NBMODES cherche une **dérive linéaire** jusqu'à ±5 Hz/s (réglable de ±2 à ±6 dans l'onglet Décodage), la corrige et réessaie. Les lignes récupérées ainsi finissent par **d**. Méthode MadModem d'IZ6NNH.

## Décodages a priori (AP) et filtre a priori

Les décodages a priori (marqués a1…a9, q1…q3) sont les plus faibles mais aussi les plus exposés à l'erreur. Le **filtre a priori** (**Voir › Benchmark a priori**) :

- retient les décodages AP plus faibles que le seuil (par défaut −22 dB) et les écrit seulement dans ALL.TXT ;
- les montre avec la marque **[PSK]** quand l'émetteur est actif sur PSK Reporter dans les 5 dernières minutes, ou **[BIS]** quand le même message revient dans une période suivante ;
- **montre toujours tout de suite** les messages pour vous de la station avec laquelle vous êtes en QSO.

À partir de 50 MHz le filtre est désactivé par défaut (case «Aussi à partir de 50 MHz»). La fenêtre du benchmark montre les statistiques et permet d'afficher à la main les lignes retenues (marque **[MAN]**, jamais passée à la séquence automatique) ou de faire confiance à un émetteur pour la session.

### Comment ça marche, pas à pas

Un message FT8 ou FT4 compte 77 bits : 29 pour le premier indicatif, 29 pour le second et 19 pour le reste (report, locator, RR73 et type de message). L'émetteur ajoute 14 bits de contrôle et 83 de correction : 174 en tout. Le décodeur travaille ainsi :

1. Il essaie d'abord sans aucune aide. S'il réussit, la ligne sort sans code.
2. Sinon, il suppose une partie du message, par exemple les deux indicatifs, comme s'il l'avait reçue parfaitement, et ne cherche que le reste.
3. Il vérifie le résultat : il doit s'accorder avec le signal et avec les 14 bits de contrôle. Sinon rien ne sort. Le contrôle peut se tromper : par hasard, un essai sur 16 384 passe, et les essais sont nombreux. C'est de là que viennent les lignes fausses.
4. Si le contrôle passe, la ligne sort avec le code de l'aide utilisée.

| AP | Bits supposés | Bits à lire |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | aucun : il vérifie seulement si ce message est là |

Selon les auteurs de WSJT-X, l'AP fait gagner jusqu'à 4 dB, avec un peu plus de faux décodages. **a7** et **a8** travaillent autrement : ils comparent le signal à une liste de messages complets et gardent le plus ressemblant.

### Quelles aides il essaie à chaque moment du QSO

Cela dépend du message choisi (Tx1…Tx6), car il indique au décodeur la réponse à attendre :

| Message choisi | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 et a6 demandent l'indicatif du DX dans sa case. a7, a8 et a9 ont leurs propres règles, dans le tableau des codes.

### Quand l'AP ne peut pas aider

- **Case du DX vide ou fausse.** Vide : a3…a6 ne sont pas essayés. Fausse : le décodeur cherche la mauvaise station, et une ligne fausse porterait justement cet indicatif. Videz la case une fois le QSO fini.
- **Loin de votre fréquence.** a3…a6 sont cherchés seulement près de votre fréquence RX (en FT8 aussi TX) : si le DX a bougé, suivez-le.
- **Activer AP désactivé**, ou indicatifs composés : avec le décodeur de WSJT-X, certaines aides ne sont pas essayées.

### Comment juger une ligne AP

Regardez la partie **lue**, pas la partie supposée : dans «IC8TEM K1ABC R-15 a3», le décodeur n'a lu que «R-15». Faites-lui confiance si la station était déjà là, avec une fréquence et un DT semblables, et si le message est celui que vous attendez à ce point du QSO. Doutez d'un indicatif jamais entendu, d'un locator qui ne va pas avec le pays ou d'un DT étrange. Dans le doute, attendez une période de plus : un vrai message se répète d'habitude, un faux presque jamais.

### Ce que veut dire chaque code

Le code dit **ce que le décodeur a supposé connu** : cette partie du message, il ne l'a pas lue dans le signal, il l'a supposée. Le reste (les «???»), il l'a vraiment lu. Plus il y a de parties supposées connues, plus il sort de signaux faibles, mais plus la ligne risque d'être fausse.

En FT8 deux décodeurs travaillent : le **multithread** (par défaut, il vient de JTDX) et celui de **WSJT-X** (avec le multithread désactivé). Ils cherchent les mêmes choses, avec quelques différences écrites dans le tableau. Dans les exemples vous êtes IC8TEM et la case DX Call contient K1ABC (locator FN42).

| Code | Ce qu'il suppose connu | Quand il apparaît | Confiance, exemple |
|---|---|---|---|
| **a1** | «CQ ??? ???» : seulement que c'est un CQ (en contest «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | quand vous appelez CQ ou n'êtes pas en QSO, et après votre 73 ; avec le multithread aussi quand vous appelez un DX ou lui envoyez le report | assez : indicatif et locator sont lus dans le signal ; vérifiez un indicatif jamais entendu. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???» : votre indicatif en premier | avec le multithread seulement dans les 2 minutes après une de vos émissions ; avec WSJT-X quand vous appelez CQ, appelez un DX, envoyez le report ou le 73 | assez : quelqu'un vous appelle, mais l'indicatif de cette station est lu dans un signal faible : vérifiez-le. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???» : votre indicatif et celui du DX | pendant le QSO, avec un indicatif normal (sans `/` bizarres) dans la case DX Call, seulement près de votre fréquence RX ou TX : à 5 Hz près en HF, 15 Hz sur 6 et 4 m, 50 Hz à partir de 144 MHz (avec WSJT-X toujours 50 Hz) | bonne : il ne reste à lire que le report, le R ou le locator. `IC8TEM K1ABC R-15 a3` |
| **a4** | tout le message «IC8TEM K1ABC RRR» | après que vous avez envoyé le R et report (Tx3) ou RRR/RR73 (Tx4), à la même distance de la RX ou TX que a3 | le décodeur vérifie seulement que ce message est là : en général juste, mais sur un signal très faible ce peut être un faux. `IC8TEM K1ABC RRR a4` |
| **a5** | tout le message «IC8TEM K1ABC 73» | comme a4 | comme a4. `IC8TEM K1ABC 73 a5` |
| **a6** | tout le message «IC8TEM K1ABC RR73» | comme a4 | comme a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | les deux indicatifs d'une ligne décodée 30 s plus tôt (même période, paire ou impaire), à la même fréquence et au même DT. Le décodeur essaie toutes les suites possibles (report, R et report, RRR, RR73, 73, locator) et garde la plus claire ; si la ligne d'avant était un CQ, il n'essaie que le même CQ. Valable pour toutes les stations, pas seulement pour votre QSO | FT8 seulement. En général depuis la phase tardive (décodeur MSHV), comme «a7 (L)», même avec l'AP désactivé ; dans le décodeur principal seulement avec le multithread désactivé, l'AP activé et hors Fox/Hound | moyenne : si la station s'est arrêtée ou a changé de fréquence, ce peut être un «fantôme» de la ligne d'avant. Pour le filtre a priori un a7 ne confirme pas un autre a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | une liste de messages complets entre vous et le DX : «IC8TEM K1ABC» seul ou avec report (de −30 à +30), R et report, RRR, RR73, 73 ou locator, et «CQ K1ABC FN42» | FT8 seulement, seulement sur votre fréquence RX (±5 Hz), avec indicatif **et** locator du DX dans les cases, AP activé, hors Fox/Hound, et seulement si dans cette période aucune ligne n'est sortie à moins de 3 Hz de votre fréquence RX | le décodeur choisit le message de la liste le plus proche du signal. Il sert à finir un QSO difficile ; avec le «?» il est peu sûr. `IC8TEM K1ABC R-18 a8` |
| **a9** | les autres aides du multithread : le CQ du DX que vous suivez, avec son locator («CQ K1ABC FN42»), ses RR73 et 73 vers n'importe qui («??? K1ABC RR73»), aussi avec un indicatif composé ; les messages de votre QSO attendus près de votre fréquence RX ; les aides en Hound. Aussi les lignes du décodage large bande (MSHV) avec un type d'AP de 9 ou plus | FT8, décodeur multithread | le moins sûr : vérifiez-le toujours avant de répondre. `W1XYZ K1ABC RR73 a9` |
| **aN d** | comme aN (par exemple «a3 d») : ligne récupérée avec la dérive et trouvée avec cette aide a priori | FT8, récupération de la dérive (à partir de 144 MHz), AP activé | comme le sigle aN ; le filtre a priori la retient comme les autres lignes AP. `IC8TEM K1ABC -15 a3 d` |

En Q65 le code commence par **q** :

| Code | Ce qu'il suppose connu | Confiance, exemple |
|---|---|---|
| **q0** | rien : décodage normal, pas a priori | comme une ligne sans code. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | comme a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | comme a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???», ou une liste de messages complets entre vous et le DX, comme a8 | comme a3 ou a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», après que vous avez envoyé le R et report | comme a4 (rare) |
| **q5** | la liste de q3, en cherchant aussi la dérive du signal | comme a8 (rare) |

Le chiffre après le code Q65 compte les périodes additionnées par la moyenne («q32» = q3 sur 2 périodes). Le «#» final veut dire que la station (en mode pile-up Q65) signale qu'elle a copié la dernière émission de son correspondant. Le filtre a priori traite q1…q5 comme a1…a9 ; q0 non.

Autres signes dans la même colonne :

- **?** après le message, texte gris : décodage AP de faible qualité ou signal à la limite en FT8 et FT4 (en FT4, le moteur sensible est toujours activé depuis la 1.19.0). Un a8 le reçoit quand la ressemblance avec le message choisi est faible. Un a7 ne l'a jamais.
- **(L)** : la ligne vient de la phase tardive ; il peut suivre un code («a7 (L)»). Seul, ce n'est pas une aide a priori.
- **d** : ligne récupérée avec la dérive (voir «Dérive (à partir de 144 MHz)»). Si elle a été trouvée avec une aide a priori, le sigle précède le «d» («a3 d», voir le tableau) et le filtre a priori la retient comme les autres lignes AP.

Dans les autres modes : **FT4** n'a que a1, a2, a3 et a6 (a3 et a6 seulement à moins de 50 Hz de votre fréquence RX, pas d'AP en Fox/Hound) ; **FST4** a a1, a2, a3 et a6 ; **JT65** avec AP a «aN», avec un chiffre de plus s'il utilise la moyenne. En Hound et en contest le contenu de a1…a6 change un peu (par exemple a1 = «CQ TEST ???»), et en Hound le multithread marque a9 une grande partie de ses décodages AP.

## Bruit et perturbations

- **NB2** (FT8, «avec et sans») : une passe avec le noise blanker et une sans.
- **AGC −60 dB** : si la radio ne permet pas de changer l'AGC par CAT, il y a une atténuation RX logicielle réglable par bande.

# Couleurs, notifications et filtres

## Couleurs des lignes

Les couleurs suivent JTDX : **la couleur s'applique toujours à toute la ligne**.

- Le **texte** indique le type de message : CQ en noir, messages pour vous en rouge et gras, lignes de votre DX avec d'autres en gris.
- Le **fond** indique ce qui est nouveau : DXCC, carré, préfixe, indicatif, aussi «sur la bande» ou «dans le groupe de bandes».
- **Déjà contactés** : barrés.
- Les couleurs servent pour toutes les lignes, y compris les reports, RRR et RR73.

L'ordre de priorité et les couleurs se changent dans **Paramètres › Couleurs**, pour toutes les bandes ou par groupes (HF, VHF, UHF, Up).

### Thème sombre : lignes grises et lignes en gras

Dans les thèmes sombres le texte normal est presque blanc, donc le gris et le gras se remarquent davantage qu'avec le thème clair. Ce ne sont pas des défauts : ils disent ce qu'est la ligne.

- **Gris** (couleur « autres messages standard », #9eb3a9 par défaut dans le thème sombre, modifiable dans Paramètres › Notifications) :
  - **ton DX** (l'indicatif du champ DX) est en QSO avec une autre station : ses lignes passent en gris, tu vois qu'il est occupé et qu'il ne faut pas cliquer dessus ;
  - avec **« colorer chaque ligne »** activé, toutes les lignes de QSO entre d'autres (reports, R-xx, RR73) qui ne sont pas CQ ou 73 ;
  - les **décodages incertains** (a priori avec « ? »), dans la couleur « incertain ».
- **Gras** :
  - les messages **pour toi** (ton indicatif en premier), dans la couleur « mon indicatif » (vert clair en thème sombre, rouge foncé en thème clair), comme dans JTDX ;
  - les lignes qui apportent une **nouveauté** (DXCC, carré, préfixe ou indicatif nouveau) : toute la ligne prend le fond de la couleur de la nouveauté.

Les lignes CQ et 73 ont la couleur de texte « CQ » (presque blanc en thème sombre, noir en thème clair) et le fond de la nouveauté, s'il y en a une.


## Contacté par groupe de bandes

Dans la carte Filtres, **«Contacté = groupe de bandes entier»** : un indicatif contacté sur une bande du groupe (HF 1,8–28 MHz, ou à partir de 50 MHz) compte comme contacté sur toutes. À partir de 50 MHz un nouveau DXCC ou carré sur la bande reste à contacter.

## Notifications

**Paramètres › Notifications** contient les quatre éléments de JTDX : autres messages standard, RR73/73, texte et fond inversés, et les **marques** (rouge/bleu, masquer le caractère AP). Les **alertes sonores** sont désactivées par choix.

## Filtres

- **Outils › Filtres : DXCC, carrés, continents…** : continents en pastilles, DXCC et carrés à montrer ou masquer, «seulement nouveaux», et la pastille **masquer mon continent** (pris de votre indicatif, comme dans JTDX). Les lignes filtrées restent dans ALL.TXT ; **les lignes pour vous passent toujours**.
- **Filtres de messages** (comme dans JTDX) : masquer le texte libre, les messages de contest et de télémétrie.
- **Stations LoTW uniquement** et **Masquer les stations qui n'utilisent pas LoTW**.
- **Filtres UDP** (désactivés par défaut) : seuls les CQ et les messages pour vous vont vers JTAlert, GridTracker et similaires, jamais les décodages incertains. Depuis la 1.19.0, les lignes masquées par les autres filtres sont envoyées quand même.
- **Bypass** (en-tête de l'Activité de la bande) : montre tout pendant un moment ; jamais actif en même temps que Filtres et CQ/73.
- **Highlight callsigns, grids and countries** (mettre en évidence indicatifs, carrés et pays) comme dans JTDX : les lignes que vous cherchez en capitales italiques dans votre couleur, sans rien masquer.
- Qui vous appelle est toujours en **rouge** (fond rouge, texte noir) dans toutes les vues.
- **☰ › Décodage › Lines to show › Hide partially transmitted messages** (lignes à afficher › masquer les messages émis en partie ; depuis la 1.11.0, comme dans JTDX) : si vous changez de message dans les 2 secondes après le début de l'émission, la ligne du message envoyé à moitié est remplacée par la nouvelle.

# Faire un QSO

## Double-clic et premier message

Un **double-clic** sur un décodage prépare le QSO. Vous pouvez choisir de commencer par **Tx1** (indicatifs et locator) ou directement par le **report** (Tx2). Avec un **clic droit** sur une ligne vous choisissez «Appeler avec le locator (Tx1)» ou «Appeler avec le report (Tx2)» pour ce seul QSO.

Avec des indicatifs composés ou non standard, Tx1 est obligatoire. En Fox/Hound c'est le double-clic qui décide ; avec Multi Answer activé, le double-clic met la station en file.

## Séquence automatique

- Elle fonctionne comme dans WSJT-X, plus la règle de JTDX : si la station appelée ne répond pas et qu'une station appelée dans les 2 dernières minutes répond, la séquence automatique **la suit** (lignes `W2` dans le journal). Cela ne s'applique pas sous Multi Answer par slots.
- L'émission ne part pas s'il est trop tard : en FT8 dans les 4,5 s du début de la période, en FT4 dans les 1,8 s. Au-delà, le message tronqué ne pourrait plus être décodé.
- Le QSO est enregistré comme dans WSJT-X. Avec Multi Answer le même indicatif n'est pas enregistré deux fois en 10 minutes.
- **Tx CQ** : la fréquence du CQ à côté ne peut être tapée qu'avec **Tx CQ** activé. Avec un indicatif composé hors de la liste courte, **Tx CQ** est grisé ; depuis la 1.11.0 il devient gris tout de suite, aussi quand vous fermez les Paramètres ou changez de sous-profil.

## Recherchés et DXpéditions

**Accessoires › FT8/FT4 › Listes Recherchés (W&P) et DXpéditions…** : indicatifs, préfixes (avec `*`), entités DXCC et locators. Les lignes correspondantes prennent leur couleur. Quand vous enregistrez un QSO avec une station recherchée, elle sort de la liste toute seule. Fox, Hound, SuperFox et SuperHound se choisissent dans **☰ › Automation › DXpedition (Fox/Hound)** (aussi dans *Décodage › Mode*) ; un bouton rouge montre l'état. En quittant le FT8, Fox et Hound se désactivent en même temps qu'Activer Tx.

# Multi Answer

**Multi Answer** (du MSHV de LZ2HV) répond à plusieurs stations : l'une après l'autre, ou ensemble dans des **slots simultanés** comme le Fox de WSJT-X. Activez-le avec **Accessoires › FT8/FT4 › Multi Answer** ou **☰ › Automation › Multi Answer** ; les options sont dans **Options Multi Answer…**. Depuis la 1.19.0, il est toujours désactivé au démarrage de NBMODES : il faut l'activer à chaque fois.

## La file

Les stations qui vous appellent entrent dans une file, rangée ainsi :

1. les stations avec **«Répondre maintenant»** (clic droit sur une ligne) ;
2. les stations **à mi-QSO** (elles vous ont déjà envoyé R+report ou RRR) ;
3. ensuite selon votre choix : nouveautés (DXCC, carré), la plus lointaine, la plus forte ou l'ordre d'arrivée.

Les stations déjà contactées sont sautées. Double-clic sur une ligne = la mettre en file ; Ctrl+clic = la retirer. Si vous cliquez une station qui ne vous appelait pas, le QSO part de Tx1.

## Slots simultanés et messages composés

- Avec plusieurs slots, les signaux sont additionnés à 60 Hz d'écart, comme le Fox. Deux stations reçoivent la réponse ensemble avec le message composé **SMSG** («C1 RR73; C2 <MOI> report»), seulement avec des indicatifs standard.
- Les indicatifs composés ou non standard sont envoyés entre **< >** comme le fait WSJT-X.
- Avec moins de QSO que de slots, un **slot libre lance CQ** (comme dans MSHV).
- Les marques des slots et de la file se voient sur le spectre.

## Limites et déblocage

Sans déblocage, plusieurs slots ne sont permis qu'en HF à plus de 4 kHz des fréquences standard. En VHF (≥ 50 MHz), près des fréquences standard et avec FT8 Activity il y a **1 slot**. La case **Débloquer** (comme dans MSHV-IC8TEM) enlève ces limites : utilisez-la avec discernement.

## Phase tardive et Multi Answer

- Un appel trouvé par la phase tardive dans les 3 s, avec une file vide, reçoit la réponse tout de suite dans la même période.
- Les décodages lents des périodes passées **vont toujours dans la file** pour la période suivante.
- Multi Answer ne s'arrête qu'avec Arrêter Tx, le watchdog ou une erreur. Chaque choix est dans le journal (lignes `MULTI ANSWER`).

# Chasse W&P+

La **Chasse W&P+** (des dérivés de WSJT-Z) cherche les stations intéressantes et les appelle toute seule. Activez-la avec le bouton **Chasse W&P+** de la carte QSO (aussi dans **☰ › Automation**) ; le bouton ⚙ ouvre les options.

- **File prioritaire** : Ctrl+double-clic sur une ligne (▶ n en fin de ligne).
- **Choix du suivant** : nouveau DXCC, carré ou bande, avec SNR, LoTW, continent («hors de mon continent») ou «la plus lointaine» ; d'abord celles qui vous entendent sur PSK Reporter (📶).
- **Pounce** : jusqu'à 8 appels à une station, puis on passe à la suivante ; jamais deux fois la même station sur la bande.
- **Auto CQ**, **Auto Answer** (qui répond à votre CQ passe juste après la file), alternance, limite de QSO, écoute sans TX, RR73 rapide, arrêt en cas d'inactivité.

La Chasse et Multi Answer **ne fonctionnent pas ensemble** : en activer un désactive l'autre. FT8 Activity désactive aussi la Chasse. Chaque choix est dans le journal (lignes `CACCIA`).

# FT8 Activity du mercredi

Pour la soirée **ft8activity.it** : **Accessoires › FT8/FT4 › Wednesday FT8 Activity**.

- En l'activant, choisissez l'**heure de début de la soirée** : les QSO précédents ne comptent pas comme déjà contactés. Le journal n'est pas modifié.
- Un seul slot, pas de SMSG. Le tableau compte QSO, multiplicateurs (carrés à 4 caractères) et score.
- À l'activation, NBMODES vérifie **CALL3.TXT** et lance toutes les mises à jour (LoTW, CALL3, locators manquants de G7VRD) avec un résumé.
- **Jour et heure** (*Options FT8 Activity…*) : toujours conseillé **mercredi 17:00–21:00 UTC**, qui est aussi le réglage par défaut ; on peut choisir d'autres jours et horaires, toujours en UTC. S'il est activé au démarrage mais que ce n'est pas le jour choisi, il reste éteint ce jour-là et revient tout seul la fois suivante.
- **Extrait ADIF à envoyer** : à l'heure de fin apparaît le résumé de la soirée avec la question «Veux-tu l'extrait ADIF du journal à envoyer ?» ; la même question est une case de la fenêtre de fermeture du programme. Si vous répondez oui, vous choisissez où l'enregistrer (`FT8Activity_<date>_<call>.adi`) et le fichier s'ouvre. Avec «Arrêter FT8 Activity toute seule à l'heure de fin» le tableau s'arrête aussi.
- **Locator du QSO** : avec l'activité activée, le locator enregistré vient de la comparaison des sources, dans cet ordre : décodages, chat ON4KST (si vous êtes connecté), PSK Reporter, cluster DM4X. Une source plus basse peut seulement préciser le locator à 6 caractères dans le même carré. La comparaison est dans le journal détaillé (lignes «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **Période T/R par bande** : 30 s sur 2 m, 15 s sur 6 et 4 m (réglable). Les messages courts **Sh** sont désactivés par défaut. **F Tol** est au maximum par défaut (500 Hz).
- **Tous les pings** : chaque ping avec son propre SNR, comme dans MSHV.
- **Décodeurs MSK144** (*Décodage › Décodeurs MSK144*) : **Automatique** (par défaut) utilise toujours WSJT-X et MSHV ensemble, même sur les PC lents ; vous pouvez aussi choisir WSJT-X + MSHV, WSJT-X seul ou MSHV seul. Avec les deux, les lignes sont marquées **(W)**, **(M)** ou **(WM)** si les deux les trouvent. Les dB de MSHV sont ramenés à l'échelle de WSJT-X.
- **Fichiers WAV** : avec «Enregistrer les décodés», un WAV court pour chaque ping décodé (0,5 s avant et 1,5 s après), pas la période entière.
- **ZAP et NB2** : ils enlèvent les porteuses fixes et les impulsions courtes sans toucher aux pings.
- Dans les modes MS l'**AGC doit être désactivé** : NBMODES le demande par une fenêtre et le désactive par CAT quand il le peut.

## Affichage MS

Dans les modes meteor scatter s'ouvre l'**affichage MS** (à la place du Graphique rapide de WSJT-X) :

- zoom sur le ping et période entière avec waterfall et courbe de puissance ;
- lignes rouges sur les décodages et **liste de tous les pings de la période**, aussi ceux non décodés (ligne grise avec «—») : **double-clic** sur un ping non décodé = le décoder, clic droit = fenêtre étroite ou double ;
- sous la liste la **statistique de la session** : périodes avec pings, pings trouvés et décodés (%), lignes, durée moyenne et maximale, meilleur signal ;
- **clic gauche** sur un ping = décodage étroit, **clic droit** = décodage plus large, toujours à la profondeur maximale ;
- case **Auto (réseau neuronal)** : un petit réseau reconnaît météores, avions, étincelles et porteuses et choisit tout seul les zones à redécoder, avec une fraction du CPU.

Depuis la 1.11.0 la fenêtre de l'affichage MS est plus petite d'un tiers, avec la même taille de texte.

## FSK441, JTMS, ISCAT, JT6M, FSK315 et MSKMS

Ces modes utilisent les **décodeurs et générateurs de MSHV** dans NBMODES, en réception et en émission. Le mode se choisit dans l'affichage MS. Les lignes vont dans l'Activité de la bande et dans ALL.TXT avec le nom du mode. Le décodeur MSHV montre déjà tous les pings.

## Points chauds

Sur les lignes des modes MS apparaissent les **angles des points chauds** A et B (azimut direct ± δ, table AMS), comme dans MSHV.

## Macros comme dans MSHV

Les macros Tx1–Tx7 comme dans MSHV (aussi pour MSK144, FT8, FT4, Q65 et JT65) sont dans l'onglet **Macros TX** des Paramètres ; **☰ › Outils › MS macros (as MSHV)…** (macros MS comme MSHV) l'ouvre. Les macros par défaut donnent les mêmes messages qu'avant.

# EME

- **Q65 Pile-up** (*Décodage › Q65 Pile-up (DXpédition EME)*) : liste des appelants dans la carte Q65, clic = appeler, # = vous a copié, FTOL multiple.
- **Fenêtre EME…** (*Accessoires › EME*) : tableau des spots VHF+ avec azimut et élévation de la Lune pour vous et pour le DX, Dgrd et la marque ✓ quand la Lune est visible des deux. Double-clic = indicatif DX.
- **Ouvrir le chat EME (emechat.com)** : il s'ouvre dans le navigateur externe (Edge). Si Edge ou WebView2 posent problème, utilisez **Réparer Edge / WebView2…**.
- **Températures de bruit EME…** : la température de bruit du récepteur par bande, utilisée dans le calcul du Dgrd.

# VHF : tropo, avions, chat et rotor

## Aircraft scatter

**Accessoires › Aircraft scatter** : à partir de 144 MHz, avec le locator du DX, NBMODES lit les positions des avions (adsb.fi, OpenSky en secours) et vous prévient quand un avion traverse le volume commun. La fenêtre montre l'avion, l'altitude (FL et mètres), le début et la durée de la fenêtre et le Doppler. Les options excluent les avions sous votre horizon et ceux dont l'angle d'arrivée est trop élevé ; vous pouvez envoyer les fenêtres au DX par KST. La fenêtre **☰ › Outils › Aircraft data (exchange with the services)…** (données des avions, échanges avec les services) montre chaque échange avec adsb.fi, VHF e Superiori et OpenSky.

## Chat KST

**Accessoires › Chat & Cluster › Chat KST…** : client ON4KST en trois volets (messages, stations, saisie), avec distance et azimut de chaque station, un point avion (violet = maintenant, rouge = dans les 3 minutes) et un carré vert si la station est confirmée sur PSK Reporter. Le mot de passe reste seulement dans le trousseau de Windows. Sur 160/80 m il utilise la salle Low Band.

## DX cluster

**Accessoires › Chat & Cluster › DX cluster…** : fenêtre avec filtres de bande et de mode ; clic = QSY et indicatif DX, double-clic = appel. Depuis le clic droit sur un décodage vous pouvez envoyer un spot au cluster ou à DXSummit (toujours avec confirmation). La fenêtre **Telnet cluster** montre le texte du serveur.

**Cluster DM4X** (dm4x.ddns.net:8500, spots de PSK Reporter) : il se connecte tout seul quand le soulignement PSK Reporter est activé, avec votre indicatif et «-7». Qui vous spotte est souligné en jaune tout de suite, pendant 30 minutes ; le locator à 6 caractères déclaré par celui qui spotte corrige CALL3.TXT. Connexion attendue jusqu'à 60 s, nouvelles tentatives à partir de 60 s.

## Qui m'entend et alerte tropo/Es

- **Accessoires › Fenêtres › Qui m'entend (PSK Reporter)…** : pays, stations, distance, SNR et azimut de la dernière demi-heure.
- **Alerte tropo/Es** : si vos décodages montrent des distances au-delà de 800 km sur 2 m ou de 1500 km sur 6 m, NBMODES vous prévient avec la direction et les stations. Il n'utilise que vos décodages, sans réseau.

## Rotor

**Outils › Rotor (rotctld)…** : avec le serveur rotctld de Hamlib, un double-clic sur un décodage tourne l'antenne vers le DX ; un avertissement signale quand le DX est hors du lobe. Pour l'aircraft scatter il y a aussi PstRotator par UDP (port 12040). **☰ › Outils › Station (rotator, power, SWR)…** (station : rotor, puissance, ROS) réunit le rotor (tourner, arrêter, vers le DX, long path) et la mesure de puissance de la radio dans une seule fenêtre. Dans les modes meteor scatter le rotor peut viser les points chauds A/B.

# Satellites et crossband

**Outils › Crossband RX/TX (satellites, split)...** sert à recevoir et émettre sur des bandes différentes :

- **QO-100** (FT8/FT4, non inverseur) ;
- **RS-44** (inverseur : la montée se fait en LSB) ;
- **160 m Asie** (split 1840/1908 kHz) ;
- une **paire personnalisée**.

Fonctionnement :

1. Il faut **Fonctionnement en split «Transceiver» ou «Simuler»** : RX et TX vont à la radio séparément.
2. Les oscillateurs des transverters, convertisseurs ou LNB se mettent dans **Paramètres › Fréquences** : décalage RX sur la bande de descente, décalage TX sur la bande de montée.
3. La paire n'est active que quand le cadran RX est près de sa fréquence. Sous la fréquence apparaît «⇄ TX … MHz» (orange si l'émission serait refusée).
4. **L'émission n'est jamais automatique** et elle est refusée si la radio n'est pas sur la fréquence TX calculée ou si la montée est hors du transpondeur.
5. Le QSO est enregistré comme LoTW le veut : montée dans FREQ/BAND, descente dans FREQ_RX/BAND_RX, PROP_MODE SAT et SAT_NAME.

La **correction RX** compense la dérive du LNB de QO-100 : réglez-la jusqu'à ce que la balise tombe où elle doit.

# SDR et écoute large bande

## Sources SDR

**Fichier › Source SDR en réception…** connecte un SDR à la place (ou à côté) de l'audio de la radio :

- **SDRplay** (RSP1 et famille) avec l'API SDRplay installée à part ;
- **TCI I/Q** (ExpertSDR, SunSDR) ;
- **ExtIO** pour HDSDR, y compris la sortie I/Q de l'IC-7610 avec la DLL Icom ; la DLL doit avoir la même architecture que NBMODES (DLL 64 bits avec la version x64, 32 bits avec la version x86) ;
- **KiwiSDR** (I/Q ou audio) par le réseau, en réception seulement ;
- **SpyServer** (Airspy, HF+, RTL-SDR) par le réseau, en réception seulement ;
- **RTL-SDR par le réseau (rtl_tcp)** : adresse et options dans le champ «Fichier ou DLL», par exemple `192.168.1.20:1234 gain=30 ppm=-2` ; vide = 127.0.0.1:1234 ;
- **SDRangel** par l'API REST.

Les SDR que NBMODES ne pilote pas directement se pilotent avec SDRangel.

### Double écoute

À partir du même flux I/Q NBMODES peut écouter **deux fréquences ensemble** (par exemple MSK144 sur 144,360 et FSK441 sur 144,370), avec deux décodeurs et deux affichages MS. Il n'y a toujours qu'une émission, depuis la radio.

## Écoute large bande HF

**Outils › Écoute large bande HF (SDR)…** décode beaucoup de canaux ensemble pour trouver où travaillent les DXpéditions :

- tapez les fréquences séparées par des virgules, aussi avec le mode (`14.074, 14.080 FT4, 14.090 FT8+FT4`), ou utilisez **Remplir** pour un canal tous les 2,8 kHz sur tout le segment numérique ;
- les modes peuvent être FT8, FT4, FT2 ou mixtes (FT8+FT4, FT8+FT4+FT2) ;
- l'onglet **DX entendus** met en évidence les nouveaux DXCC ; les spots vers le cluster ou DXSummit demandent toujours confirmation ; PSK Reporter est facultatif et désactivé ;
- l'onglet **DX alerts** (alertes DX) a une ligne pour chaque DX à appeler, avec les bandes et les modes où il est entendu ;
- un petit réseau neuronal regarde le spectre de chaque canal et donne la priorité à ceux qui ont un signal.

**Combien de canaux ?** Sur un PC ancien (2 cœurs, 4 Go) : au plus environ **8 canaux FT8 ou FT4, ou 4 FT2, ou 4 FT8+FT4**. Sur un PC récent : jusqu'à 20 canaux FT8 ou FT4. Si le PC ne suit pas, la ligne d'état indique «N périodes sautées».

# Journal et services réseau

- **Journal ADIF** : comme dans WSJT-X. «Déjà contacté» se lit directement dans le journal ADIF.
- **QRZ Logbook et Club Log** : *Fichier › Journal › Envoi du log (QRZ, Club Log)*. En fin de QSO il est envoyé ; les identifiants restent dans le trousseau ; si un envoi échoue il reste en file.
- **Options venues de JTDX** (désactivées par défaut) : distance dans le commentaire du QSO, double-clic qui copie l'indicatif, DX Call et Grid vides à la sortie.
- **Programme des bandes FT8** : un tableau de 24 heures UTC avec la bande de chaque heure ; le changement n'a jamais lieu pendant une émission ou un QSO.
- **CALL3.TXT et LoTW** : *Fichier › Listes et bases de données* met à jour CALL3.TXT et la liste LoTW, aussi chaque jour, et complète les locators manquants avec G7VRD. Le CALL3.TXT installé avec le programme contient déjà les locators fixes des journaux d'IC8TEM (bloc `// [NBMODES-FISSI]`), vhf.csv et le call3 de JTDX ; au premier démarrage d'une nouvelle version votre CALL3.TXT est réécrit une fois (le précédent reste dans CALL3.bak). Vos entrées manuelles restent au-dessus de tout. Depuis la 1.11.0 CALL3.TXT est lu en une fraction de seconde ; les locators appris sont écrits au plus une fois par heure et à la fermeture, et pendant que la liste est relue la barre d'état affiche «Preparing the callsign list…» (préparation de la liste des indicatifs…).
- **Locators changés** : quand une station émet un locator différent de CALL3 pendant au moins 3 périodes dans 2 minutes différentes, NBMODES le met à jour. Un petit réseau apprend des résultats réels et ne peut que devenir plus strict.

# Outils de contrôle

## Journal détaillé

Chaque version de test écrit le journal détaillé `NBMODES-verbose.log` dans le dossier des données (`%LOCALAPPDATA%\NBMODES-IC8TEM`), avec les heures en **UTC**. Il contient les caractéristiques du PC, chaque décodage, chaque choix de la séquence automatique, de Multi Answer, de la Chasse et de la phase tardive, chaque option changée (avant → après) et les mesures des ressources. C'est la première chose à envoyer quand quelque chose ne va pas.

Les anciennes lignes vont dans le dossier `verbose-archive`, un fichier par jour ; depuis la 1.11.0 les fichiers plus anciens que **Garder dans les archives** (30 jours par défaut) sont effacés tout seuls. Le fichier en cours n'est jamais effacé.

## Signaler un problème

**Aide › Signaler un problème…** prépare un zip avec le journal détaillé, ALL.TXT et des captures d'écran, à envoyer à IC8TEM.

## Quand NBMODES ne répond pas

Depuis la 1.11.0 NBMODES surveille sa propre fenêtre. S'il reste figé pendant **60 secondes** (plus longtemps juste après le démarrage, avec une fenêtre de dialogue ouverte ou pendant les opérations longues), il prépare tout seul le paquet d'assistance et l'enregistre sur le **Bureau** (ou dans Documents), puis ouvre la fenêtre **«NBMODES is not responding»** (NBMODES ne répond pas) avec l'endroit où il a mis le paquet, à envoyer à IC8TEM avec quelques mots sur ce que vous faisiez. Choisissez **Wait** (attendre ; si NBMODES se rétablit, la fenêtre disparaît toute seule) ou **Fermer** (NBMODES se ferme tout de suite). NBMODES ne se ferme jamais tout seul.

## Ressources

**Aide › Ressources (RAM et CPU)…** montre la RAM et le CPU de chaque processus en pourcentage du PC. Au-delà de 30 % (moyenne sur 60 s) un avertissement part. Les mêmes mesures sont dans le journal (lignes `RISORSE`) toutes les 5 minutes.

## Mises à jour automatiques

**Aide › Mises à jour automatiques…** (Windows seulement) : NBMODES consulte GitHub environ 90 secondes après **chaque démarrage** puis, tant qu'il reste ouvert, **toutes les 24 heures** ; si GitHub ne répond pas, il réessaie au bout d'une heure. **Vérifier maintenant** fonctionne toujours. Il ne regarde que les versions officielles. Il télécharge la nouvelle version tout seul, la vérifie (SHA-256) et demande «**Install now?**» (Installer maintenant ?). Avec **Install now** (installer maintenant) NBMODES se ferme et redémarre **aussitôt** avec la même radio, si la station est au repos. Si vous êtes en émission, si Activer Tx est activé ou si une autre fenêtre est ouverte, un avertissement vous dit quoi faire ; si vous ne faites rien, la mise à jour démarre toute seule après 2 minutes sans activité de la station, de la souris ni du clavier ; avec **Plus tard** il redemande au démarrage suivant. Avant d'installer il garde une copie de sauvegarde et revient à la version précédente si quelque chose se passe mal. La copie de sauvegarde (dossier `.nbm-old`) est effacée au premier démarrage réussi de la nouvelle version ; si la nouvelle version ne démarre pas, réinstallez la précédente depuis la page des versions. Il n'interrompt jamais une émission. Aucun jeton GitHub n'est nécessaire. Depuis la 1.9.0 ou la 1.10.0, installez la version actuelle une fois à la main (voir «Comment passer à la 1.11.0»). L'option s'appelle **Check, download and verify by itself, then ask before installing** (vérifier, télécharger et contrôler tout seul, puis demander avant d'installer ; activée par défaut).

## Fichiers enregistrés

«Supprimer les fichiers enregistrés après 30 jours» et «Conserver les fichiers WAV enregistrés» n'effacent que les fichiers qui portent les noms que leur donne le programme, jamais d'autres fichiers du dossier. Depuis la 1.19.0, les WAV enregistrés occupent au maximum 5 Go, ou la taille que vous choisissez dans *Fichier › Enregistrer › Espace maximal pour les WAV enregistrés*.

## Banc d'essai des décodeurs FT8

**Voir › Banc d'essai des décodeurs FT8…** montre, pour chaque période FT8, d'où vient chaque décodage :

| Colonne | Signification |
|---|---|
| Date et heure UTC, bande, MHz, mode | la période |
| Décodeur | *beta8* (décodeur à un thread) ou *multithread* |
| Total | toutes les lignes de la période |
| b8 passe 1, 2, 3 et total b8 | les trois passes du décodeur FT8 de WSJT-X 3.3.0-beta8 |
| SD | le décodeur SD du décodeur multithread |
| BP+OSD | le LDPC normal du décodeur multithread |
| FT8S | le décodeur FT8S du décodeur multithread |
| Autres | récupération de la dérive, NB2, a7, a8 |

Les passes beta8 n'existent qu'avec le décodeur à un thread ; SD, BP+OSD et FT8S seulement avec le multithread. Les totaux sont en bas de la fenêtre. Les mêmes données vont dans le fichier **NBMODES-decoder-benchmark.csv** (à côté de ALL.TXT, il s'ouvre avec Excel ou LibreOffice) et dans le journal détaillé (lignes `BENCHMARK DECODER`). Les décodages de la phase tardive ne sont pas comptés ici : ils ont leurs propres lignes `FASE TARDIVA`.

## JTDX en parallèle

**Outils › Tests et comparaisons › JTDX en parallèle (comparaison)** : ouvre JTDX sans CAT ni PTT sur le même audio et compare les décodages période par période. À la fermeture tout revient comme avant.

# Problèmes fréquents

| Symptôme | Que vérifier |
|---|---|
| Aucun décodage | Carte État : y a-t-il de l'audio ? Horloge rouge ? (écart NTP au-delà de 0,5 s) |
| Décodages en retard, périodes perdues | *Décodage › Puissance du PC* : laissez la réduction des candidats en Automatique ; fermez les autres programmes ; regardez les lignes `NBM decode load level` |
| «CAT : réponses manquantes» | Un autre programme utilise le même port CAT : branchez-le sur le serveur rigctld de NBMODES |
| L'émission ne part pas | Watchdog expiré ? Trop tard dans la période (au-delà de 4,5 s en FT8) ? Crossband actif sans split ? |
| Bande refusée par la radio | La radio n'a pas cette bande : choisissez une autre fréquence ou un transverter |
| Lignes AP qui arrivent en retard | C'est le filtre a priori : attendez la confirmation ou baissez le seuil dans le benchmark |
| La fenêtre n'entre pas dans l'écran | *Voir › Disposition de la fenêtre principale › Automatique* et, sous 1600×900, *Petit écran* ; ou la vue compacte ou JTDX |
| Les mises à jour n'arrivent pas (1.9.0 ou 1.10.0) | Installez la 1.19.0 une fois à la main avec l'installateur x64 ou x86 de GitHub |
| Un deuxième NBMODES ne peut pas émettre («écoute seulement») | Un autre NBMODES pilote la même radio : fermez-le et redémarrez celui-ci |
| La radio ne répond pas, cadre rouge après 45 s | Débranchez le câble USB de la radio quelques secondes (ou éteignez et rallumez la radio) : NBMODES se reconnecte tout seul |
| Le programme se ferme ou se bloque | S'il reste figé 60 s, la fenêtre «NBMODES is not responding» (NBMODES ne répond pas) prépare un zip sur le Bureau : envoyez-le à IC8TEM. Sinon *Aide › Signaler un problème…* et envoyez le zip |

# Raccourcis utiles

| Touche | Action |
|---|---|
| F1 | Guide d'utilisation en ligne de WSJT-X |
| F2 | Paramètres |
| F3 | Raccourcis clavier |
| Ctrl+Maj+M | Menu ☰ (toutes les vues) |
| Échap | Arrêter TX |
| Alt+F1…F6 | Activer TX et envoyer Tx1…Tx6 |
| Ctrl+Maj+P | Vue compacte |

La liste complète est dans **Aide › Raccourcis clavier** et **Aide › Commandes spéciales de la souris**.

# Remerciements

NBMODES-IC8TEM est un logiciel libre (GPL-3.0) d'**IC8TEM**, basé sur :

- **WSJT-X** de K1JT, K9AN, G4WJS et l'équipe WSJT ;
- **JTDX** (couleurs, filtres, séquence automatique, traductions) ;
- **MSHV** de LZ2HV (Multi Answer, modes meteor scatter, décodeurs FT8/FT4) ;
- **WSJT-Z** et ses dérivés (Chasse WP+) ;
- **VU2CPL** (idées pour la base commune) ;
- **MadModem** d'IZ6NNH (récupération de la dérive).

Un merci particulier aux **bêta-testeurs** :

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

et à tous les radioamateurs qui essaient les versions de test et envoient leurs journaux.
