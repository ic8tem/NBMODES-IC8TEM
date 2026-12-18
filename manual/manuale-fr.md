---
title: "NBMODES-IC8TEM — Manuel d'utilisation"
subtitle: "Version 1.5.0 · décembre 2026"
lang: fr
toc-title: "Sommaire"
---

# Qu'est-ce que NBMODES

NBMODES-IC8TEM est un programme pour les modes numériques radioamateurs. Il est basé sur **WSJT-X 3.3.0-beta8** (K1JT et l'équipe WSJT) et en conserve tous les modes et décodeurs. Il ajoute des fonctions reprises de **JTDX** et de **MSHV** (LZ2HV) et d'autres écrites spécialement pour la VHF, le meteor scatter, l'EME et le DX en HF.

Le programme est conçu **aussi pour les PC anciens** : Windows 7, 4 Go de RAM et 2 cœurs suffisent. Chaque fonction lourde s'adapte à la puissance du PC, et l'usage de la RAM et du CPU se voit dans **Aide › Ressources (RAM et CPU)…**.

En bref, par rapport à WSJT-X vous avez :

- une fenêtre principale redessinée, avec une colonne de commandes à droite et des dispositions automatiques pour les petits écrans ;
- la **phase tardive** FT8/FT4, qui relit chaque période avec d'autres décodeurs et récupère les signaux les plus faibles ;
- le **Multi Answer** de MSHV (plusieurs QSO à la fois, messages composés) et la **Chasse WP+** ;
- les modes meteor scatter de MSHV (FSK441, JTMS, ISCAT, JT6M) et un **affichage MS** pour les pings ;
- chat KST, DX cluster, aircraft scatter, fenêtre EME, rotor, alertes d'ouverture tropo/Es ;
- des sources SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel) et l'**écoute large bande** en HF ;
- le **filtre a priori**, qui retient les décodages AP douteux jusqu'à leur confirmation ;
- des mises à jour silencieuses, un journal détaillé et un bouton pour signaler les problèmes.

Ce manuel s'ouvre aussi dans le programme : **Aide › Manuel de NBMODES…** affiche une fenêtre avec un sommaire cliquable, la recherche (Ctrl+F) et le bouton **Ouvrir le PDF** pour l'imprimer.

> **À propos des noms.** Dans ce manuel les commandes sont écrites comme elles apparaissent en français : *Menu › Sous-menu › Élément*. Dans une autre langue les noms changent, mais la position reste la même.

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

1. Lancez l'installateur `NBMODES-IC8TEM-…-win64.exe` et suivez les étapes. NBMODES s'installe à côté de WSJT-X et de JTDX sans les toucher : dossiers, paramètres et journaux sont séparés.
2. L'installateur ne contient pas l'API SDRplay ni la DLL Icom pour ExtIO : si vous en avez besoin, téléchargez-les sur les sites des fabricants.
3. Au premier démarrage s'exécute le **test de réception automatique** : il vérifie l'audio, le CAT, le décodeur sur des fichiers WAV de test, les dossiers et le réseau, et écrit le résultat dans le journal détaillé (lignes `COLLAUDO`). Il n'émet jamais.

## Premier démarrage guidé

Au premier démarrage une fenêtre propose, étape par étape, de :

- **importer les paramètres** de WSJT-X, JTDX ou MSHV (**Fichier › Importer les paramètres de WSJT-X / JTDX / MSHV…**). Les fichiers des autres programmes sont seulement lus : vous voyez un aperçu et les paramètres s'appliquent quand vous appuyez sur OK ;
- **importer le journal** de QLog, Log4OM, CQRLOG ou d'un fichier ADIF (**Fichier › Journal › Importer des QSO**). Le journal d'origine n'est jamais modifié ;
- vérifier **indicatif, locator et carte son**. Si la carte son manque, un avertissement le signale tout de suite.

Pour tout refaire depuis le début, utilisez **Fichier › Reconfiguration guidée…**, qui reprend les mêmes étapes.

## Profils de station

Si vous utilisez plusieurs radios ou stations, chaque configuration WSJT-X est un **profil**. Le menu **Profils** de la barre de menus les liste : le profil actif est coché, les autres s'activent d'un clic (radio, audio et tous les paramètres du profil changent ensemble).

# La fenêtre principale

## Les zones de la fenêtre

- **Activité de la bande** (à gauche) : tous les décodages de la période.
- **Fréquence Rx** : les lignes de votre fréquence de réception et du QSO en cours.
- **Carte des commandes** : messages Tx1–Tx6, fréquence, horloge, grands boutons (Activer Tx, Arrêter Tx, Moniteur, Accord), volumes RX et TX.
- **Colonne de droite** : les cartes repliables **État**, **Files et listes**, **Décodage**, FT8 Activity et Filtres. Faites glisser la bande sur le bord pour l'élargir ou la rétrécir ; double-clic pour revenir à la largeur automatique.
- **Pastilles des modes et des bandes** : en haut ou à droite en colonne (**Voir › Bandes et modes à droite**). Avec **Voir › Boutons des modes et des bandes…** vous choisissez quelles pastilles afficher.

## Disposition automatique et petits écrans

**Voir › Disposition de la fenêtre principale** propose trois choix :

- **Automatique** : NBMODES choisit la disposition selon la largeur et la hauteur de la fenêtre ;
- **Activité de la bande sur toute la hauteur** : décodages à gauche sur toute la hauteur, commandes à droite ;
- **Classique** : la disposition de WSJT-X.

Si la disposition choisie n'entre pas dans la fenêtre, NBMODES utilise la plus proche qui entre et l'écrit dans le journal (ligne «Disposizione finestra»).

### Vue compacte (deux NBMODES côte à côte)

**Voir › Vue compacte** (Ctrl+Maj+P) sert à garder deux NBMODES l'un à côté de l'autre sur un écran 1920×1080, par exemple un par radio. À la place de la barre de menus et des pastilles il y a une seule ligne :

- **☰** ouvre tous les menus (aussi avec Ctrl+Maj+M) ;
- le **nom de l'instance** (celui donné avec `-r`, par exemple `nbmodes.exe -r "IC-9700"`) dans sa couleur ; la couleur est aussi le bord supérieur de la ligne et se change avec **Voir › Couleur de l'instance…** ;
- les listes déroulantes **Bande** et **Mode**, puis fréquence, heure UTC, période TX, niveau audio et état du CAT.

L'Activité de la bande prend toute la hauteur à gauche ; à droite restent Fréquence Rx, la carte des commandes et dessous **Multi Answer** (désactivé : une petite carte avec **Activer**). Les cartes État, Files et listes et Décodage, la légende et les pastilles disparaissent. En WSPR la colonne des cartes reste. Appuyez de nouveau sur Ctrl+Maj+P pour revenir à la fenêtre complète.

Sur les écrans plus petits que 1600×900, **Paramètres › Général › Écran** propose l'élément **Petit écran** : boutons et champs plus fins et police MS Shell Dlg 2 en 8 points. Avec **Automatique** le programme décide au démarrage.

## Carte État

La carte **État** montre dans une grille : radio et CAT, TX, puissance et ROS, activité en cours, dernière émission, Doppler, réseau, audio, usage de la RAM et du CPU. Si la radio ne répond pas, si l'audio manque plus de 10 secondes ou si le CAT perd des réponses, l'avertissement apparaît ici et non dans une fenêtre surgissante.

## Horloge et période

- La grande **horloge UTC** montre aussi l'écart avec le serveur NTP (par défaut `pool.ntp.org`, à changer avec le bouton droit). Au-delà de ±0,5 s elle devient rouge.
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

### Plusieurs programmes sur la même radio

NBMODES offre un **serveur rigctld** (127.0.0.1:4532) et un **serveur TCI** (ws://127.0.0.1:41001) aux autres programmes : **Outils › Serveurs pour d'autres programmes**. C'est mieux qu'un répartiteur de port : si NBMODES voit sur son port CAT des réponses destinées à un autre programme, il vous le signale dans la carte État («CAT : réponses manquantes»).

## Audio

Comme dans WSJT-X. En plus, la carte État a un indicateur du niveau d'entrée et signale l'audio manquant. Les volumes **Vol RX** et **Vol TX** sont dans la rangée des grands boutons ; la valeur en dB peut être tapée à la main.

## Général : séquence automatique

- **Watchdog TX** : minutes d'émission sans intervention après lesquelles l'émission s'arrête. La même valeur se trouve aussi dans la fenêtre principale.
- **Répétitions sans réponse** et **puis CQ** : après combien d'émissions du même message sans réponse la séquence automatique abandonne (4 par défaut, 0 = jamais). Avec *puis CQ* désactivé (par défaut) l'émission s'arrête (Activer Tx éteint, l'indicatif DX reste) ; avec *puis CQ* activé le DX est effacé et le programme revient au CQ. Valable avec *Auto Seq* activé, pas avec Multi Answer, Fox/Hound et les contests.
- **MS : abandonner après** : dans les QSO aléatoires en meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), avec Auto activé, après combien de minutes sans un ping de la station appelée le programme revient au CQ (10 par défaut, 0 = jamais).
- **Filtrage du journal** (sous les données de la station) : «Utiliser l'indicatif actuel» et «Filtrer le journal à partir de la date/heure». Ils garantissent que seuls les bons QSO comptent comme «déjà contactés».

## Journal et LoTW

Utilisateurs LoTW : un indicatif compte comme utilisateur LoTW s'il a téléchargé il y a moins de N jours **ou** après une date choisie. La marque LoTW en fin de ligne s'active dans **Voir › Apparence**.

# Décodage

## FT8 et FT4 en trois temps

NBMODES décode chaque période FT8 à trois moments :

1. **décodages anticipés** vers 11,8 et 13,5 s, pour voir tout de suite les signaux forts ;
2. **décodage final** vers 14,7 s, celui qui pilote la séquence automatique ;
3. **phase tardive** (*Décodage › Phase tardive FT8/FT4 (3e décodage : beta8, MSHV, Decodium)*) : pendant la période suivante, dans un processus séparé, le même audio est relu par le décodeur beta8, par MSHV et par Decodium. Les lignes trouvées ainsi portent **(L)** dans la colonne des annotations et passent par un filtre contre les faux décodages (format, ALLCALL7/CALL3, indicatifs entendus dans la dernière heure).

La phase tardive est **automatique** : elle se désactive si le décodage final arrive en retard ou si le PC est à sa limite, et se réactive quand tout revient à l'heure. Les lignes `FASE TARDIVA` du journal disent ce qu'elle a fait. En test elle a donné environ 4 % de lignes en plus en FT8.

Les lignes tardives se cliquent comme les autres. Si une ligne tardive est une réponse pour vous et arrive **dans les 3 secondes** du début de la période (1,8 s en FT4), Multi Answer répond tout de suite dans cette période.

> Sous Windows 7 Decodium ne démarre pas (il faut Qt6) : la phase tardive continue avec beta8 et MSHV.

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

## Bruit et perturbations

- **NB2** (FT8, «avec et sans») : une passe avec le noise blanker et une sans.
- **AGC −60 dB** : si la radio ne permet pas de changer l'AGC par CAT, il y a une atténuation RX logicielle réglable par bande.

# Couleurs, notifications et filtres

## Couleurs des lignes

Les couleurs suivent JTDX : **la couleur s'applique toujours à toute la ligne**.

- Le **texte** indique le type de message : CQ en noir, messages pour vous en rouge et gras, lignes de votre DX avec d'autres en gris.
- Le **fond** indique ce qui est nouveau : DXCC, carré, préfixe, indicatif, aussi «sur la bande» ou «dans le groupe de bandes».
- **Déjà contactés** : barrés.
- Les couleurs ne servent que pour les lignes à contacter (CQ, 73, qui vous appelle), pour éviter un effet «arlequin».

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
- **Filtres UDP** : seuls les CQ et les messages pour vous vont vers JTAlert, GridTracker et similaires, jamais les décodages incertains.

# Faire un QSO

## Double-clic et premier message

Un **double-clic** sur un décodage prépare le QSO. Vous pouvez choisir de commencer par **Tx1** (indicatifs et locator) ou directement par le **report** (Tx2). Avec un **clic droit** sur une ligne vous choisissez «Appeler avec le locator (Tx1)» ou «Appeler avec le report (Tx2)» pour ce seul QSO.

Avec des indicatifs composés ou non standard, Tx1 est obligatoire. En Fox/Hound c'est le double-clic qui décide ; avec Multi Answer activé, le double-clic met la station en file.

## Séquence automatique

- Elle fonctionne comme dans WSJT-X, plus la règle de JTDX : si la station appelée ne répond pas et qu'une station appelée dans les 2 dernières minutes répond, la séquence automatique **la suit** (lignes `W2` dans le journal). Cela ne s'applique pas sous Multi Answer par slots.
- L'émission ne part pas s'il est trop tard : en FT8 dans les 4,5 s du début de la période, en FT4 dans les 1,8 s. Au-delà, le message tronqué ne pourrait plus être décodé.
- Le QSO est enregistré comme dans WSJT-X. Avec Multi Answer le même indicatif n'est pas enregistré deux fois en 10 minutes.

## Recherchés et DXpéditions

**Accessoires › FT8/FT4 › Listes Recherchés (WP) et DXpéditions…** : indicatifs, préfixes (avec `*`), entités DXCC et locators. Les lignes correspondantes prennent leur couleur. Quand vous enregistrez un QSO avec une station recherchée, elle sort de la liste toute seule.

# Multi Answer

**Multi Answer** (du MSHV de LZ2HV) répond à plusieurs stations : l'une après l'autre, ou ensemble dans des **slots simultanés** comme le Fox de WSJT-X. Activez-le avec **Accessoires › FT8/FT4 › Multi Answer** ; les options sont dans **Options Multi Answer…**.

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

# Chasse WP+

La **Chasse WP+** (des dérivés de WSJT-Z) cherche les stations intéressantes et les appelle toute seule. Activez-la avec le bouton **Chasse WP+** de la carte QSO ; le bouton ⚙ ouvre les options.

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
- **Décodeurs MSK144** (*Décodage › Décodeurs MSK144*) : **Automatique** (par défaut) utilise WSJT-X et MSHV ensemble sur les PC rapides et MSHV seul sur les lents (2 cœurs ou moins, ou décodeur WSJT-X au-delà de 35 % du temps : ligne «Decoder MSK144» dans le journal) ; vous pouvez aussi choisir WSJT-X + MSHV, WSJT-X seul ou MSHV seul. Avec les deux, les lignes sont marquées **(W)**, **(M)** ou **(WM)** si les deux les trouvent. Les dB de MSHV sont ramenés à l'échelle de WSJT-X.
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

## FSK441, JTMS, ISCAT, JT6M, FSK315 et MSKMS

Ces modes utilisent les **décodeurs et générateurs de MSHV** dans NBMODES, en réception et en émission. Le mode se choisit dans l'affichage MS. Les lignes vont dans l'Activité de la bande et dans ALL.TXT avec le nom du mode. Le décodeur MSHV montre déjà tous les pings.

## Points chauds

Sur les lignes des modes MS apparaissent les **angles des points chauds** A et B (azimut direct ± δ, table AMS), comme dans MSHV.

# EME

- **Q65 Pile-up** (*Décodage › Q65 Pile-up (DXpédition EME)*) : liste des appelants dans la carte Q65, clic = appeler, # = vous a copié, FTOL multiple.
- **Fenêtre EME…** (*Accessoires › EME*) : tableau des spots VHF+ avec azimut et élévation de la Lune pour vous et pour le DX, Dgrd et la marque ✓ quand la Lune est visible des deux. Double-clic = indicatif DX.
- **Ouvrir le chat EME (emechat.com)** : il s'ouvre dans le navigateur externe (Edge). Si Edge ou WebView2 posent problème, utilisez **Réparer Edge / WebView2…**.
- **Températures de bruit EME…** : la température de bruit du récepteur par bande, utilisée dans le calcul du Dgrd.

# VHF : tropo, avions, chat et rotor

## Aircraft scatter

**Accessoires › Aircraft scatter** : à partir de 144 MHz, avec le locator du DX, NBMODES lit les positions des avions (airplanes.live, OpenSky en secours) et vous prévient quand un avion traverse le volume commun. La fenêtre montre l'avion, l'altitude (FL et mètres), le début et la durée de la fenêtre et le Doppler. Les options excluent les avions sous votre horizon et ceux dont l'angle d'arrivée est trop élevé ; vous pouvez envoyer les fenêtres au DX par KST.

## Chat KST

**Accessoires › Chat & Cluster › Chat KST…** : client ON4KST en trois volets (messages, stations, saisie), avec distance et azimut de chaque station, un point avion (violet = maintenant, rouge = dans les 3 minutes) et un carré vert si la station est confirmée sur PSK Reporter. Le mot de passe reste seulement dans le trousseau de Windows. Sur 160/80 m il utilise la salle Low Band.

## DX cluster

**Accessoires › Chat & Cluster › DX cluster…** : fenêtre avec filtres de bande et de mode ; clic = QSY et indicatif DX, double-clic = appel. Depuis le clic droit sur un décodage vous pouvez envoyer un spot au cluster ou à DXSummit (toujours avec confirmation).

**Cluster DM4X** (dm4x.ddns.net:8500, spots de PSK Reporter) : il se connecte tout seul quand le soulignement PSK Reporter est activé, avec votre indicatif et «-7». Qui vous spotte est souligné en jaune tout de suite, pendant 30 minutes ; le locator à 6 caractères déclaré par celui qui spotte corrige CALL3.TXT. Connexion attendue jusqu'à 60 s, nouvelles tentatives à partir de 60 s.

## Qui m'entend et alerte tropo/Es

- **Accessoires › Fenêtres › Qui m'entend (PSK Reporter)…** : pays, stations, distance, SNR et azimut de la dernière demi-heure.
- **Alerte tropo/Es** : si vos décodages montrent des distances au-delà de 800 km sur 2 m ou de 1500 km sur 6 m, NBMODES vous prévient avec la direction et les stations. Il n'utilise que vos décodages, sans réseau.

## Rotor

**Outils › Rotor (rotctld)…** : avec le serveur rotctld de Hamlib, un double-clic sur un décodage tourne l'antenne vers le DX ; un avertissement signale quand le DX est hors du lobe. Pour l'aircraft scatter il y a aussi PstRotator par UDP (port 12040).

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
- **ExtIO** pour HDSDR, y compris la sortie I/Q de l'IC-7610 avec la DLL Icom ;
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
- un petit réseau neuronal regarde le spectre de chaque canal et donne la priorité à ceux qui ont un signal.

**Combien de canaux ?** Sur un PC ancien (2 cœurs, 4 Go) : au plus environ **8 canaux FT8 ou FT4, ou 4 FT2, ou 4 FT8+FT4**. Sur un PC récent : jusqu'à 20 canaux FT8 ou FT4. Si le PC ne suit pas, la ligne d'état indique «N périodes sautées».

# Journal et services réseau

- **Journal ADIF** : comme dans WSJT-X. «Déjà contacté» se lit directement dans le journal ADIF.
- **QRZ Logbook et Club Log** : *Fichier › Journal › Envoi du log (QRZ, Club Log)*. En fin de QSO il est envoyé ; les identifiants restent dans le trousseau ; si un envoi échoue il reste en file.
- **Options venues de JTDX** (désactivées par défaut) : distance dans le commentaire du QSO, double-clic qui copie l'indicatif, DX Call et Grid vides à la sortie.
- **Programme des bandes FT8** : un tableau de 24 heures UTC avec la bande de chaque heure ; le changement n'a jamais lieu pendant une émission ou un QSO.
- **CALL3.TXT et LoTW** : *Fichier › Listes et bases de données* met à jour CALL3.TXT et la liste LoTW, aussi chaque jour, et complète les locators manquants avec G7VRD. Le CALL3.TXT installé avec le programme contient déjà les locators fixes des journaux d'IC8TEM (bloc `// [NBMODES-FISSI]`), vhf.csv et le call3 de JTDX ; au premier démarrage d'une nouvelle version votre CALL3.TXT est réécrit une fois (le précédent reste dans CALL3.bak). Vos entrées manuelles restent au-dessus de tout.
- **Locators changés** : quand une station émet un locator différent de CALL3 pendant au moins 3 périodes dans 2 minutes différentes, NBMODES le met à jour. Un petit réseau apprend des résultats réels et ne peut que devenir plus strict.

# Outils de contrôle

## Journal détaillé

Chaque version de test écrit le journal détaillé `NBMODES-verbose.log` dans le dossier des données (`%LOCALAPPDATA%\NBMODES-IC8TEM`), avec les heures en **UTC**. Il contient les caractéristiques du PC, chaque décodage, chaque choix de la séquence automatique, de Multi Answer, de la Chasse et de la phase tardive, chaque option changée (avant → après) et les mesures des ressources. C'est la première chose à envoyer quand quelque chose ne va pas.

## Signaler un problème

**Aide › Signaler un problème…** prépare un zip avec le journal détaillé, ALL.TXT et des captures d'écran, à envoyer à IC8TEM.

## Ressources

**Aide › Ressources (RAM et CPU)…** montre la RAM et le CPU de chaque processus en pourcentage du PC. Au-delà de 30 % (moyenne sur 60 s) un avertissement part. Les mêmes mesures sont dans le journal (lignes `RISORSE`) toutes les 5 minutes.

## Mises à jour automatiques

**Aide › Mises à jour automatiques…** : NBMODES consulte GitHub toutes les 30 minutes (après une erreur réseau il réessaie après une heure) et télécharge la nouvelle version en silence. Elle ne s'installe que quand la station est au repos : pas d'émission, Activer Tx éteint et aucune fenêtre ouverte depuis au moins 2 minutes. Ensuite NBMODES redémarre avec la même radio.

## Banc d'essai des décodeurs FT8

**Voir › Banc d'essai des décodeurs FT8…** montre, pour chaque période FT8, d'où vient chaque décodage :

| Colonne | Signification |
|---|---|
| Date et heure UTC, bande, MHz, mode | la période |
| Décodeur | *beta8* (décodeur à un thread) ou *multithread* |
| Total | toutes les lignes de la période |
| b8 passe 1, 2, 3 et total b8 | les trois passes du décodeur FT8 de WSJT-X 3.3.0-beta8 |
| SD | le décodeur SD du décodeur multithread |
| superldpc | le LDPC de Decodium, quand BP et OSD ne suffisent pas |
| BP+OSD | le LDPC normal du décodeur multithread |
| FT8S | le décodeur FT8S du décodeur multithread |
| Autres | récupération de la dérive, NB2, a7, a8 |

Les passes beta8 n'existent qu'avec le décodeur à un thread ; SD, superldpc, BP+OSD et FT8S seulement avec le multithread. Les totaux sont en bas de la fenêtre. Les mêmes données vont dans le fichier **NBMODES-decoder-benchmark.csv** (à côté de ALL.TXT, il s'ouvre avec Excel ou LibreOffice) et dans le journal détaillé (lignes `BENCHMARK DECODER`). Les décodages de la phase tardive ne sont pas comptés ici : ils ont leurs propres lignes `FASE TARDIVA`.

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
| La fenêtre n'entre pas dans l'écran | *Voir › Disposition de la fenêtre principale › Automatique* et, sous 1600×900, *Petit écran* |
| Le programme se ferme ou se bloque | *Aide › Signaler un problème…* et envoyez le zip |

# Raccourcis utiles

| Touche | Action |
|---|---|
| F1 | Guide d'utilisation en ligne de WSJT-X |
| F2 | Paramètres |
| F3 | Raccourcis clavier |
| Échap | Arrêter TX |
| Alt+F1…F6 | Activer TX et envoyer Tx1…Tx6 |
| Ctrl+Maj+P | Vue compacte |

La liste complète est dans **Aide › Raccourcis clavier** et **Aide › Commandes spéciales de la souris**.

# Remerciements

NBMODES-IC8TEM est un logiciel libre (GPL-3.0) d'**IC8TEM**, basé sur :

- **WSJT-X** de K1JT, K9AN, G4WJS et l'équipe WSJT ;
- **JTDX** (couleurs, filtres, séquence automatique, traductions) ;
- **MSHV** de LZ2HV (Multi Answer, modes meteor scatter, décodeurs FT8/FT4) ;
- **Decodium** (troisième décodeur de la phase tardive) ;
- **WSJT-Z** et ses dérivés (Chasse WP+) ;
- **VU2CPL** (idées pour la base commune) ;
- **MadModem** d'IZ6NNH (récupération de la dérive).

Un merci particulier aux **bêta-testeurs** :

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Ermanno, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG

et à tous les radioamateurs qui essaient les versions de test et envoient leurs journaux.
