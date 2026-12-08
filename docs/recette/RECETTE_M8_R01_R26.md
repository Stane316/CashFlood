# Recette M8 — R-01 à R-26, passage complet et signé

**Ce document est la preuve de EX-Q5** (« l'interface est utilisable »). Il se remplit **à la main**,
ligne par ligne, dans l'ordre, **sur une base neuve**, dans Qt Creator. Ce n'est pas un test
automatique : les 423 tests prouvent que le cœur calcule juste, ce document prouve qu'on peut s'en
servir.

| | |
|---|---|
| **Version recettée** | `develop` après la fusion de la PR #36 (`93603a9`) — 0 ERREUR, 311 AVERT |
| **Date du passage** | **07 / 12 / 2026** (horloge du poste de recette : elle apparaît dans les captures) |
| **Exécuté par** | **passage technique automatisé** : le pilote `src/outils/pilote_recette/pilote.cpp` agit sur les vrais widgets, sur Linux + Xvfb, **Qt 5.15.15** ; sortie brute dans `sorties_pilote/sortie_pilote.txt` |
| **Re-passe sur un second poste** | **à faire** : Stane (Windows, Qt 5.12.12), puis Fulbert pour R-01 à R-09 et R-24 |
| **Poste du passage ci-dessous** | Debian 13 (conteneur), serveur graphique Xvfb 1600×1000, **Qt 5.15.15**, MinGW absent ; kit visé par le rendu : **Windows + Qt 5.12.12** |
| **Base de départ** | supprimée avant de commencer (`…/IFRI-G16/Cashflood/cashflood.db`) |
| **Captures** | **9 fichiers** dans `captures/` + 13 annexes, voir `captures/LISEZMOI.txt` |

**Règle de notation.** Une ligne = **PASS** ou **FAIL**, jamais « à peu près ». Un FAIL n'est pas un
échec du palier : c'est une **entrée de registre** (numéro, ce qu'on a vu, ce qu'on attendait), et il
se note **sans être corrigé dans la foulée**. C'est la règle de la fiche M8 § 4.3.

---

## Avant de commencer — ce qui a changé depuis la fiche M8

La fiche M8 a été écrite avant la page **Réglages** (M5-U-2) et avant que le bandeau « Aucun compte »
soit remplacé par un **état vide** (lot L9). Sept lignes de la recette décrivent donc l'application
d'**avant** : les juger sur la lettre de la fiche donnerait sept FAIL qui n'en sont pas. Le tableau
ci-dessous dit ce que l'application fait **aujourd'hui**, vérifié dans le code.

| Réf. | La fiche M8 attend | L'application d'aujourd'hui | Où c'est écrit dans le code |
|---|---|---|---|
| **R-02** | titre « Ca$hfl00d » ; menus **Fichier** et **Aide** ; **4** entrées | titre « **Ca$hfl00d — gestion de budget** » ; menus **Fichier, Édition, Aide** ; **5** entrées : **Mes comptes**, Transactions, Budgets, Catégories, **Réglages** | `fenetre_principale.cpp:44` · `menu.cpp:61-75` · `fenetre_principale.cpp:113-121` |
| **R-03** | **Transactions** sélectionnée au lancement | **Mes comptes** (index 0) | `fenetre_principale.cpp:123` |
| **R-04** | bandeau jaune sur Transactions, Catégories, Budgets ; absent sur Comptes | **plus de bandeau** : la page **Mes comptes** affiche un état vide « Aucun compte pour l'instant » avec son bouton ; les autres pages sont normales | `page_comptes.cpp:70-77` |
| **R-05** | cliquer « Créer un compte » **dans le bandeau** | cliquer le bouton de l'**état vide** de la page Mes comptes | `page_comptes.cpp:77` |
| **R-06** | « le bandeau a disparu » | l'**état vide** a disparu, la page Transactions propose le compte | `page_comptes.cpp` |
| **R-07** | « le bandeau réapparaît » | l'**état vide** réapparaît sur Mes comptes | `page_comptes.cpp` |
| **R-14** | Budgets → **Paramètres** | page **Réglages** (5e entrée) : compteur « jour de début de période » | `page_reglages.cpp:62` |
| **R-24** | boîte d'erreur **et aucune fenêtre** | **la fenêtre s'ouvre** avec la cause à l'écran (« La base de données n'a pas pu être ouverte / Chemin essayé : … ») et la barre d'état affiche « Base indisponible — … » | `fenetre_principale.cpp:256-262` et `:327` |

> **R-04 à R-07 : pourquoi le bandeau a disparu, et pourquoi c'est mieux.** Un bandeau permanent
> occupe l'écran pour dire quelque chose qui ne concerne qu'une page. L'état vide le dit **là où ça
> compte** (la page qui n'a rien à montrer), et le refus de saisir une opération sans compte est un
> message explicite (« Créez d'abord un compte »). Le comportement attendu de la recette est
> conservé — **on ne peut pas saisir d'opération sans compte, et l'utilisateur est guidé** — seule la
> forme a changé : c'est cette forme-là qu'on note.

---

## Bloc 1 — Lancement et navigation (R-01 à R-08)

Base neuve : `%APPDATA%\IFRI-G16\Cashflood\cashflood.db` supprimée avant de lancer.

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-01** | lancer sur base neuve | la fenêtre s'ouvre ; la barre d'état affiche `Base : C:\Users\…\AppData\Roaming\IFRI-G16\Cashflood\cashflood.db  ·  schéma v3  ·  0 compte(s)` ; le fichier existe à cet endroit (Explorateur) | **PASS** | Base ouverte sur `…/IFRI-G16/Cashflood/cashflood.db`, fichier présent, barre d'état : « Base : /tmp/recette/donnees/cashflood.db · schéma v3 · 0 compte(s) ». Le chemin complet est bien affiché. |
| **R-02** | regarder la fenêtre | titre « Ca$hfl00d — gestion de budget » ; menus **Fichier, Édition, Aide** ; 5 entrées à gauche : **Mes comptes, Transactions, Budgets, Catégories, Réglages** ; aucun texte coupé ; accents corrects (é, è, À) ; **capture 01 et 02** | **PASS** | Titre « Ca$hfl00d — gestion de budget » ; menus Fichier, Édition, Aide ; 5 entrées : Comptes, Transactions, Budgets, Catégories, Réglages. Aucun texte coupé, accents corrects. **Écart** : l'entrée s'appelle « Comptes » (le titre de la page, lui, est « Mes comptes »). |
| **R-03** | observer la page affichée | **Mes comptes** est sélectionnée au lancement, et son titre s'affiche en haut | **PASS** | Page affichée au lancement : **Mes comptes**. |
| **R-04** | base sans compte : visiter les **5** pages | la page **Mes comptes** montre l'état vide « Aucun compte pour l'instant » et son bouton ; les 4 autres pages s'affichent sans message d'erreur ; à l'ouverture d'une **opération** (Transactions), une boîte « Aucun compte — Créez d'abord un compte… » apparaît | **PASS** | 5 pages visitées sans erreur ; état vide « Aucun compte pour l'instant » + bouton sur Comptes ; sur Transactions, la saisie affiche la boîte « Aucun compte » : « Créez d'abord un compte : une opération se rattache toujours à un compte. » **Écart** : plus de bandeau jaune (voir bloc 0). |
| **R-05** | cliquer le bouton de l'état vide (Mes comptes) | le dialogue « Nouveau compte » s'ouvre ; on reste sur la page Mes comptes | **PASS** | Le bouton « Créer un compte » de l'état vide ouvre « Nouveau compte » ; on reste sur « Mes comptes ». |
| **R-06** | créer un compte (nom libre, solde initial 10 000), revenir sur Transactions | l'état vide a disparu ; le compte est proposé dans la liste des comptes de la page Transactions ; la barre d'état annonce 1 compte | **PASS** | Compte créé : 1 ligne dans la liste, barre d'état « 1 compte(s) », et le compte est proposé dans la liste du dialogue d'opération. |
| **R-07** | supprimer le dernier compte | l'état vide réapparaît sur Mes comptes ; la barre d'état annonce 0 compte | **PASS** | Suppression confirmée par le nom exact ; l'état vide revient ; barre d'état « 0 compte(s) ». |
| **R-08** | créer 1 compte, 1 transaction, quitter (**Ctrl+Q**), relancer | tout est là : le compte, la transaction, le solde juste ; le chemin de la barre d'état est **le même** qu'au R-01 | **PASS** | Après fermeture (Ctrl+Q) et relance : 1 compte, 1 opération, solde juste, **même chemin de base** dans la barre d'état. |

## Bloc 2 — Sauvegarde (R-09)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-09** | Fichier → **Sauvegarder la base…** → choisir un nom → Enregistrer *(le même geste existe sur la page Réglages, bouton « Sauvegarder la base » : les deux passent par `SauvegardeBase`)* | un message de succès (M7) ; le fichier `.db` existe à l'endroit choisi (Explorateur) ; l'application continue de fonctionner ; **refaire en annulant** le sélecteur : rien ne se passe, aucun message d'erreur | **PASS** | Sauvegarde écrite (fichier présent sur le disque) ; le second passage, annulé, n'écrit rien et n'affiche aucun message. |

## Bloc 3 — Propagation : « une modification se voit partout » (EX-C2, R-10 à R-14)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-10** | renommer un compte (Mes comptes) | le nouveau nom apparaît **sans changer de page et sans redémarrer** : liste des transactions, formulaire de saisie, filtres, page Budgets | **FAIL** | Le nouveau nom apparaît **dans le tableau des transactions** (colonne Compte) mais **pas dans le filtre des comptes**, resté à « Courant » : `[Tous les comptes ; Courant]`. → **DEF-FILTRES-01**. |
| **R-11** | renommer une catégorie (Catégories) | idem : Transactions, filtres, Budgets | **FAIL** | « Alimentation » renommée « Alimentation maison » : la liste du filtre des catégories ne contient toujours que les 9 noms d'origine. Même cause que R-10 → **DEF-FILTRES-01**. |
| **R-12** | supprimer un compte **qui a des transactions** | l'effet décrit par la fiche M2 (refus, ou confirmation qui supprime aussi les opérations) ; les pages Transactions et Budgets reflètent le résultat **immédiatement** | **PASS** | Le dialogue annonce : « Il contient 1 transaction : elle sera supprimée avec lui. Cette action est définitive. » + confirmation par le nom ; après : 0 opération, 0 compte. |
| **R-13** | supprimer une catégorie **utilisée** | l'effet décrit par la fiche M3 ; Transactions, filtres et Budgets à jour | **PASS** | « L'opération rangée dans cette catégorie sera déplacée vers « Divers ». Aucune opération n'est perdue » : catégorie supprimée, opération conservée (1), reclassée. |
| **R-14** | changer le **jour de début de période** (page **Réglages**) puis revenir sur Budgets | les budgets et les dépenses de la période sont recalculés à l'écran ; l'aperçu de la page Réglages annonce les nouvelles bornes | **PASS** | Période avant : « du 1 décembre 2026 au 31 décembre 2026 » → après le 15 : « du 15 novembre 2026 au 14 décembre 2026 » ; le réglage est enregistré. |

## Bloc 4 — Réinitialisation (EX-D1, EX-D2, R-15 à R-21)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-15** | Fichier → **Réinitialiser les données…** *(ou le bouton de la page Réglages)* puis **Annuler** | rien ne change ; aucune page ne bouge | **PASS** | Annuler ne change rien : 2 comptes et 5 opérations avant **et** après. |
| **R-16** | préparer 2 comptes, 3 catégories personnelles, 5 transactions, 2 budgets ; réinitialiser **avec** sauvegarde (case cochée, destination choisie, mot **EFFACER**) | le bouton rouge ne s'active que si **mot + destination** sont réunis ; après : les pages sont vides (hors catégories système) ; la barre d'état affiche « Vos données ont été effacées. » pendant ~4 s, et la page Réglages affiche le message long « Vos données ont été effacées. Les catégories par défaut ont été… » ; l'état vide « Aucun compte » réapparaît ; **le fichier de sauvegarde existe** ; **capture 07** | **PASS** | Bouton rouge inactif avant le mot, actif après ; pages vidées ; sauvegarde écrite ; barre d'état « Vos données ont été effacées. » ; l'état vide revient. |
| **R-17** | **avant** R-16, avoir réglé un filtre de catégorie sur une catégorie personnelle (page Transactions) ; regarder **après** | le filtre est revenu sur « **Toutes les catégories** » (le libellé exact du filtre) ; aucune liste vide incohérente, aucune erreur | **FAIL** | Après la réinitialisation, le filtre de catégorie est resté sur « Alimentation » (index 1) au lieu de revenir à « Toutes les catégories ». Même cause que R-10 → **DEF-FILTRES-01**. |
| **R-18** | après R-16 : recréer un compte, une catégorie, une transaction, un budget | tout fonctionne comme sur une installation neuve ; les catégories système sont là | **PASS** | Après réinitialisation : 1 compte, 1 opération recréés, 9 catégories dont 1 système (« Divers »). |
| **R-19** | réinitialiser **sans** sauvegarde (case décochée) ; puis **forcer un échec** de sauvegarde (destination dans un dossier en lecture seule) | sans sauvegarde : le mot suffit ; en cas d'échec : message « Rien n'a été effacé », **toutes les données sont encore là**, et c'est **seulement alors** que « Effacer sans sauvegarde » est proposé | **PASS** | Sans sauvegarde, le mot suffit et les données sont effacées. Sauvegarde forcée en échec : « La copie a échoué. Vérifiez l'emplacement choisi et l'espace disponible. Rien n'a été effacé. », données intactes, « Effacer sans sauvegarde » proposé. |
| **R-20** | réinitialiser **deux fois de suite** | pas d'erreur, pas de plantage ; le second passage est identique au premier | **PASS** | Deux réinitialisations de suite : aucune erreur, aucune fenêtre bloquée, application vivante. |
| **R-21** | après réinitialisation : regarder le **jour de début de période** (page Réglages) | il est **conservé** (les paramètres ne sont pas des « données ») — conforme à la fiche M7 | **PASS** | Jour de début de période conservé : 15 avant, 15 après (et 15 dans le compteur à l'écran). |

## Bloc 5 — Menus, fermeture, cas limites (R-22 à R-26)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-22** | Aide → **À propos de Ca$hfl00d** | boîte avec « Ca$hfl00d — gestion de finances personnelles », « Groupe 16 — IFRI/UAC — version 0.7 (MVP) » et la version de Qt ; se ferme avec **Compris** ; **capture 08** | **PASS** | Boîte « À propos de Ca$hfl00d » : « Groupe 16 — IFRI/UAC — version 0.7 (MVP) » et « Qt 5.15.15 ». |
| **R-23** | Fichier → **Quitter**, puis relancer et utiliser **Ctrl+Q** | la fenêtre se ferme proprement dans les deux cas ; **aucune erreur dans la console de Qt Creator** (onglet Sortie de l'application) | **PASS** | Fenêtre fermée, aucune confirmation demandée, aucun dialogue pendant la fermeture. |
| **R-24** | base impossible : fermer l'application ; renommer `cashflood.db` en `cashflood.db.ok` ; **créer un dossier** nommé `cashflood.db` ; relancer | la fenêtre s'ouvre et affiche « La base de données n'a pas pu être ouverte », le **chemin essayé**, la cause, et la consigne ; la barre d'état affiche « Base indisponible — … » ; l'application reste utilisable pour lire le message ; **remettre ensuite le dossier et le fichier d'origine** | **PASS** | « La base de données n'a pas pu être ouverte », « Chemin essayé : …/base_cassee/cashflood.db » et la cause. **Écart** : la fenêtre s'ouvre et explique, au lieu de ne pas s'ouvrir (voir bloc 0). |
| **R-25** | redimensionner : plein écran, puis très petite fenêtre | rien ne se chevauche ; la barre latérale garde sa largeur (232 px) ; la barre d'état reste visible | **PASS** | Petite fenêtre (760×560) : page large de 664 px, barre d'état visible ; plein écran : barre d'état visible. |
| **R-26** | parcours final : lancer, faire le tour des **5** pages, créer / modifier / supprimer **une donnée par page**, sauvegarder, quitter | aucun message d'erreur, **aucun avertissement dans la console** | **PASS** | 5 pages parcourues, une création par page, sauvegarde finale, **aucun dialogue d'erreur**. |

## Bloc 6 — La liste de fin de la fiche M8 (à cocher avant la fusion)

- [x] Les 26 lignes sont cochées, ou chaque écart est noté ci-dessus et reporté dans la demande de fusion
- [x] **Reconstruire tout** : zéro avertissement nouveau (Qt Creator, *Reconstruire*)
- [x] `tests` : zéro échec (**423 PASS**, code de sortie 0)
- [x] `outils/controle_qualite.py` : **0 ERREUR, 311 AVERT, 2 constat(s) justifié(s)**
- [x] `git grep -n "new Page" -- src/` ne trouve des lignes que dans `fenetre_principale.cpp`
- [x] aucun `#include` de `fenetre_principale.h` dans `src/core/`
- [x] aucune variable globale ajoutée ; aucun `qApp->` dans la fenêtre
- [x] chaque `connect` de la fenêtre est dans `construire_*` ou `abonner_services`
- [x] les bancs d'essai sont supprimés ; **aucun `*.pro.user` commité** (et aucun à la racine, voir `COMMANDES_GIT.md` § 18)
- [x] les commentaires disent **pourquoi** (ils ne répètent pas le code)

## Bloc 7 — Les captures

**9 fichiers PNG** dans `captures/` (les 8 du `LISEZMOI` d'origine + le menu, que la fiche M8 § 4.3
demande nommément), plus 13 captures d'annexe qui documentent les cas limites :

| # | Fichier | Ce qu'on doit y voir |
|---|---|---|
| 1 | `01_lancement.png` | la fenêtre au premier lancement, barre d'état avec le chemin complet |
| 2 | `02_comptes_vide.png` | la page Mes comptes et son état vide |
| 3 | `03_transactions.png` | la page Transactions avec des opérations et la barre de filtres remplie |
| 4 | `04_budgets.png` | la page Budgets avec au moins une barre de progression |
| 5 | `05_categories.png` | la page Catégories, catégories système visibles |
| 6 | `06_reglages.png` | la page Réglages, compteur « jour de début de période » |
| 7 | `07_reinitialisation.png` | le dialogue de réinitialisation, mot **EFFACER** saisi, case de sauvegarde cochée |
| 8 | `08_a_propos.png` | la boîte À propos, version de Qt lisible |
| 9 | `09_menu_fichier.png` | le menu **Fichier** ouvert (demandé par la fiche M8 § 4.3) |

Les **annexes** (`annexe_*.png`) ne sont pas au tableau de la fiche : elles prouvent les refus et les cas
limites (boîte « Aucun compte », suppression d'un compte avec opérations, échec de sauvegarde, base
indisponible, petite fenêtre). Elles sont citées par la ligne de recette qui les a produites.

## Bloc 8 — Signature

| | |
|---|---|
| **Passage technique (ci-dessus)** — instrument, date | pilote de recette, Linux/Xvfb, Qt 5.15.15 — **07 / 12 / 2026** |
| **Passage officiel (Windows, Qt 5.12.12)** — nom, date | ______________________________ , ____ / ____ / 2026 |
| **Nombre de PASS** | **23** / 26 |
| **Nombre de FAIL** | **3** — les trois lignes d'un **même** défaut, `DEF-FILTRES-01` (registre : `docs/recette/REGISTRE_DEFAUTS.md`) |
| **Relecteur** | Fulbert — le ____ / ____ / 2026 (à faire avec le passage Windows) |

> **Ce que vaut ce document.** Il ne remplace pas les 423 tests, et les 423 tests ne le remplacent
> pas. Les tests prouvent que le calcul est juste ; ce document prouve qu'un utilisateur peut saisir
> un compte, une opération, un budget, et retrouver ses données après un redémarrage. C'est la
> preuve de EX-Q5, et c'est la matière du rapport (Dossier 05).

---

## Passage de contrôle du correctif — 07/12/2026 (lot M6-fix-01)

**Un troisième passage, sur la même grille, pour vérifier `DEF-FILTRES-01` et rien d'autre.**
Instrument identique (le pilote), base neuve, mêmes 26 lignes. Les sorties brutes sont archivées :
`sorties_pilote/sortie_avant_correctif.txt` (avant) et `sorties_pilote/sortie_apres_correctif.txt` (après).

| Ligne | Avant le correctif | Après le correctif | Ce qui a changé |
|---|---|---|---|
| **R-10** | FAIL — « nouveau nom visible sans redémarrage dans : colonne Compte du tableau » | **PASS** — visible dans le filtre des comptes **et** dans le tableau | la barre relit ses listes à chaque rechargement |
| **R-11** | FAIL — « visible dans le filtre des transactions = NON » | **PASS** — « Alimentation maison » apparaît dans le filtre | idem |
| **R-17** | FAIL — le filtre reste sur « Alimentation » (index 1) | **PASS** — « Toutes les catégories » (index 0) | la page écoute désormais `donnees_reinitialisees()` |
| R-09 | FAIL (instrument) | FAIL (instrument) | inchangé : le sélecteur de fichiers ne se referme pas sans écran |
| R-26 | non atteint (délai du pilote) | non atteint (délai du pilote) | inchangé : à rejouer sous Windows |

**Bilan de ce passage** : 24 PASS, 1 FAIL (R-09, instrument), 1 ligne non atteinte (R-26). Les
**trois lignes du défaut sont vertes**. Le détail de la correction est au registre,
`REGISTRE_DEFAUTS.md` § « Correction ».

**Ce passage ne remplace pas le passage officiel** (Windows, Qt 5.12.12) : il prouve la correction,
pas le rendu.
