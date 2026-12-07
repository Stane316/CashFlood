# Recette M8 — R-01 à R-26, passage complet et signé

**Ce document est la preuve de EX-Q5** (« l'interface est utilisable »). Il se remplit **à la main**,
ligne par ligne, dans l'ordre, **sur une base neuve**, dans Qt Creator. Ce n'est pas un test
automatique : les 423 tests prouvent que le cœur calcule juste, ce document prouve qu'on peut s'en
servir.

| | |
|---|---|
| **Version recettée** | `develop` après la fusion de la PR #35 (`c7e4563`) — 0 ERREUR, 311 AVERT |
| **Date du passage** | ____ / ____ / 2026 |
| **Exécuté par** | ______________________ (Stane pour le passage complet) |
| **Re-passe sur un second poste** | ______________________ (Fulbert, pour R-01 à R-09 et R-24) |
| **Poste** | Windows ______ , Qt ______ (à lire dans À propos), MinGW ______ |
| **Base de départ** | `%APPDATA%\IFRI-G16\Cashflood\cashflood.db` **supprimée** avant de commencer |
| **Captures** | 8 fichiers dans `captures/`, voir `captures/LISEZMOI.txt` |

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
| **R-01** | lancer sur base neuve | la fenêtre s'ouvre ; la barre d'état affiche `Base : C:\Users\…\AppData\Roaming\IFRI-G16\Cashflood\cashflood.db  ·  schéma v3  ·  0 compte(s)` ; le fichier existe à cet endroit (Explorateur) | ☐ PASS ☐ FAIL | |
| **R-02** | regarder la fenêtre | titre « Ca$hfl00d — gestion de budget » ; menus **Fichier, Édition, Aide** ; 5 entrées à gauche : **Mes comptes, Transactions, Budgets, Catégories, Réglages** ; aucun texte coupé ; accents corrects (é, è, À) ; **capture 01 et 02** | ☐ PASS ☐ FAIL | |
| **R-03** | observer la page affichée | **Mes comptes** est sélectionnée au lancement, et son titre s'affiche en haut | ☐ PASS ☐ FAIL | |
| **R-04** | base sans compte : visiter les **5** pages | la page **Mes comptes** montre l'état vide « Aucun compte pour l'instant » et son bouton ; les 4 autres pages s'affichent sans message d'erreur ; à l'ouverture d'une **opération** (Transactions), une boîte « Aucun compte — Créez d'abord un compte… » apparaît | ☐ PASS ☐ FAIL | |
| **R-05** | cliquer le bouton de l'état vide (Mes comptes) | le dialogue « Nouveau compte » s'ouvre ; on reste sur la page Mes comptes | ☐ PASS ☐ FAIL | |
| **R-06** | créer un compte (nom libre, solde initial 10 000), revenir sur Transactions | l'état vide a disparu ; le compte est proposé dans la liste des comptes de la page Transactions ; la barre d'état annonce 1 compte | ☐ PASS ☐ FAIL | |
| **R-07** | supprimer le dernier compte | l'état vide réapparaît sur Mes comptes ; la barre d'état annonce 0 compte | ☐ PASS ☐ FAIL | |
| **R-08** | créer 1 compte, 1 transaction, quitter (**Ctrl+Q**), relancer | tout est là : le compte, la transaction, le solde juste ; le chemin de la barre d'état est **le même** qu'au R-01 | ☐ PASS ☐ FAIL | |

## Bloc 2 — Sauvegarde (R-09)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-09** | Fichier → **Sauvegarder la base…** → choisir un nom → Enregistrer *(le même geste existe sur la page Réglages, bouton « Sauvegarder la base » : les deux passent par `SauvegardeBase`)* | un message de succès (M7) ; le fichier `.db` existe à l'endroit choisi (Explorateur) ; l'application continue de fonctionner ; **refaire en annulant** le sélecteur : rien ne se passe, aucun message d'erreur | ☐ PASS ☐ FAIL | |

## Bloc 3 — Propagation : « une modification se voit partout » (EX-C2, R-10 à R-14)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-10** | renommer un compte (Mes comptes) | le nouveau nom apparaît **sans changer de page et sans redémarrer** : liste des transactions, formulaire de saisie, filtres, page Budgets | ☐ PASS ☐ FAIL | |
| **R-11** | renommer une catégorie (Catégories) | idem : Transactions, filtres, Budgets | ☐ PASS ☐ FAIL | |
| **R-12** | supprimer un compte **qui a des transactions** | l'effet décrit par la fiche M2 (refus, ou confirmation qui supprime aussi les opérations) ; les pages Transactions et Budgets reflètent le résultat **immédiatement** | ☐ PASS ☐ FAIL | |
| **R-13** | supprimer une catégorie **utilisée** | l'effet décrit par la fiche M3 ; Transactions, filtres et Budgets à jour | ☐ PASS ☐ FAIL | |
| **R-14** | changer le **jour de début de période** (page **Réglages**) puis revenir sur Budgets | les budgets et les dépenses de la période sont recalculés à l'écran ; l'aperçu de la page Réglages annonce les nouvelles bornes | ☐ PASS ☐ FAIL | |

## Bloc 4 — Réinitialisation (EX-D1, EX-D2, R-15 à R-21)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-15** | Fichier → **Réinitialiser les données…** *(ou le bouton de la page Réglages)* puis **Annuler** | rien ne change ; aucune page ne bouge | ☐ PASS ☐ FAIL | |
| **R-16** | préparer 2 comptes, 3 catégories personnelles, 5 transactions, 2 budgets ; réinitialiser **avec** sauvegarde (case cochée, destination choisie, mot **EFFACER**) | le bouton rouge ne s'active que si **mot + destination** sont réunis ; après : les pages sont vides (hors catégories système) ; la barre d'état affiche « Vos données ont été effacées. » pendant ~4 s, et la page Réglages affiche le message long « Vos données ont été effacées. Les catégories par défaut ont été… » ; l'état vide « Aucun compte » réapparaît ; **le fichier de sauvegarde existe** ; **capture 07** | ☐ PASS ☐ FAIL | |
| **R-17** | **avant** R-16, avoir réglé un filtre de catégorie sur une catégorie personnelle (page Transactions) ; regarder **après** | le filtre est revenu sur « **Toutes les catégories** » (le libellé exact du filtre) ; aucune liste vide incohérente, aucune erreur | ☐ PASS ☐ FAIL | |
| **R-18** | après R-16 : recréer un compte, une catégorie, une transaction, un budget | tout fonctionne comme sur une installation neuve ; les catégories système sont là | ☐ PASS ☐ FAIL | |
| **R-19** | réinitialiser **sans** sauvegarde (case décochée) ; puis **forcer un échec** de sauvegarde (destination dans un dossier en lecture seule) | sans sauvegarde : le mot suffit ; en cas d'échec : message « Rien n'a été effacé », **toutes les données sont encore là**, et c'est **seulement alors** que « Effacer sans sauvegarde » est proposé | ☐ PASS ☐ FAIL | |
| **R-20** | réinitialiser **deux fois de suite** | pas d'erreur, pas de plantage ; le second passage est identique au premier | ☐ PASS ☐ FAIL | |
| **R-21** | après réinitialisation : regarder le **jour de début de période** (page Réglages) | il est **conservé** (les paramètres ne sont pas des « données ») — conforme à la fiche M7 | ☐ PASS ☐ FAIL | |

## Bloc 5 — Menus, fermeture, cas limites (R-22 à R-26)

| Réf. | Action | Résultat attendu | Verdict | Note / écart |
|---|---|---|---|---|
| **R-22** | Aide → **À propos de Ca$hfl00d** | boîte avec « Ca$hfl00d — gestion de finances personnelles », « Groupe 16 — IFRI/UAC — version 0.7 (MVP) » et la version de Qt ; se ferme avec **Compris** ; **capture 08** | ☐ PASS ☐ FAIL | |
| **R-23** | Fichier → **Quitter**, puis relancer et utiliser **Ctrl+Q** | la fenêtre se ferme proprement dans les deux cas ; **aucune erreur dans la console de Qt Creator** (onglet Sortie de l'application) | ☐ PASS ☐ FAIL | |
| **R-24** | base impossible : fermer l'application ; renommer `cashflood.db` en `cashflood.db.ok` ; **créer un dossier** nommé `cashflood.db` ; relancer | la fenêtre s'ouvre et affiche « La base de données n'a pas pu être ouverte », le **chemin essayé**, la cause, et la consigne ; la barre d'état affiche « Base indisponible — … » ; l'application reste utilisable pour lire le message ; **remettre ensuite le dossier et le fichier d'origine** | ☐ PASS ☐ FAIL | |
| **R-25** | redimensionner : plein écran, puis très petite fenêtre | rien ne se chevauche ; la barre latérale garde sa largeur (232 px) ; la barre d'état reste visible | ☐ PASS ☐ FAIL | |
| **R-26** | parcours final : lancer, faire le tour des **5** pages, créer / modifier / supprimer **une donnée par page**, sauvegarder, quitter | aucun message d'erreur, **aucun avertissement dans la console** | ☐ PASS ☐ FAIL | |

## Bloc 6 — La liste de fin de la fiche M8 (à cocher avant la fusion)

- [ ] Les 26 lignes sont cochées, ou chaque écart est noté ci-dessus et reporté dans la demande de fusion
- [ ] **Reconstruire tout** : zéro avertissement nouveau (Qt Creator, *Reconstruire*)
- [ ] `tests` : zéro échec (**423 PASS**, code de sortie 0)
- [ ] `outils/controle_qualite.py` : **0 ERREUR, 311 AVERT, 2 constat(s) justifié(s)**
- [ ] `git grep -n "new Page" -- src/` ne trouve des lignes que dans `fenetre_principale.cpp`
- [ ] aucun `#include` de `fenetre_principale.h` dans `src/core/`
- [ ] aucune variable globale ajoutée ; aucun `qApp->` dans la fenêtre
- [ ] chaque `connect` de la fenêtre est dans `construire_*` ou `abonner_services`
- [ ] les bancs d'essai sont supprimés ; **aucun `*.pro.user` commité** (et aucun à la racine, voir `COMMANDES_GIT.md` § 18)
- [ ] les commentaires disent **pourquoi** (ils ne répètent pas le code)

## Bloc 7 — Les captures

8 fichiers PNG dans `captures/`, nommés comme indiqué dans `captures/LISEZMOI.txt` :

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

## Bloc 8 — Signature

| | |
|---|---|
| **Passage complet** — nom, date | ______________________________ , ____ / ____ / 2026 |
| **Second poste (R-01 à R-09, R-24)** — nom, date | ______________________________ , ____ / ____ / 2026 |
| **Nombre de PASS** | ____ / 26 |
| **Nombre de FAIL** | ____ (chaque FAIL = une entrée de registre, avec sa gravité) |
| **Relecteur** | Fulbert — le ____ / ____ / 2026 |

> **Ce que vaut ce document.** Il ne remplace pas les 423 tests, et les 423 tests ne le remplacent
> pas. Les tests prouvent que le calcul est juste ; ce document prouve qu'un utilisateur peut saisir
> un compte, une opération, un budget, et retrouver ses données après un redémarrage. C'est la
> preuve de EX-Q5, et c'est la matière du rapport (Dossier 05).
