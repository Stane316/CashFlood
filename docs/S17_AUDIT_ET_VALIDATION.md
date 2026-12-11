# Sprint 17 — audit de `develop` et relevé des vérifications

## Référence examinée

- Dépôt public : `https://github.com/Stane316/CashFlood`
- Branche : `develop`
- Révision inspectée directement après récupération depuis GitHub : `8180c2d6d75794dfd93693b5fb8ca4d7a8fd7eb4`
- La révision contient la fusion **PR #86 — `m8-assemblage`**, merge commit `8180c2d`, et son changement M8 `c9e2035` (« finaliser les profils de démonstration »). Le préalable M8 est donc présent dans le `develop` observé; ceci ne prouve pas que le dépôt local de Stane soit à jour.
- Les métadonnées Git de cette révision sont datées du 11 décembre 2026, une date postérieure à la date locale de référence de cet audit (30 novembre 2026). Le SHA et la présence du commit de fusion sont vérifiables; cette incohérence de datation doit être signalée et ne doit pas servir à établir une chronologie indépendante.

Le commit M8 modifie les services et l’interface de démonstration, l’accueil, les budgets et plusieurs tests ciblés. Le compte rendu de recette doit continuer à séparer le comportement rapporté par l’équipe du résultat de compilations ou tests effectivement exécutés dans un environnement précis.

## Inventaire confirmé dans la révision

- QMake/C++ : `Cashflood.pro` utilise C++11 et demande `core`, `gui`, `widgets` et `sql`.
- Tests : **26** projets `.pro` sous `tests/`; **31** `.pro` dans tout le dépôt si l’on ajoute l’application et les quatre outils Qt.
- Les huit suites citées par des fiches historiques ne sont pas une liste complète des cibles actuelles. Le guide des dépendances donne les 26 noms de projets observés et distingue la suite métier agrégée des projets UI focalisés.
- Charts est activé conditionnellement dans `src/ui/graphiques/graphiques.pri`; l’application dispose d’un adaptateur de repli. SVG est conditionnel dans `src/ui/icones_svg.pri`, avec les tracés QPainter comme repli. PrintSupport est conditionnel dans `src/ui/ui.pri`, avec repli HTML.
- `resources/cashflood.ico`, `cashflood.svg`, `cashflood.png` et `cashflood.qrc` existent déjà. `Cashflood.pro` référence l’ICO avec `win32: RC_ICONS`. La recette Windows doit confirmer l’icône affichée avant de conclure que cette déclaration suffit.
- Le contrôle qualité existant est `outils/controle_qualite.py`; il ne remplace pas la vérification d’un dossier ou ZIP de livraison créée pour S17.
- `LISEZMOI.txt` contenait des consignes et compteurs MVP dépassés; il renvoie maintenant aux guides canoniques à la racine.

## Résultats des contrôles locaux effectués

Environnement : Debian 13 x86-64, QMake/Qt **5.15.15**, GCC 14.2.0, Python 3.13.18. Cet environnement ne dispose pas de Qt Charts ni de Qt Svg; ce n’est pas le kit Windows 11/Qt 5.12.12/MinGW 7.3 visé.

| Contrôle local | Résultat | Portée / réserve |
|---|---|---|
| Application QMake, `CONFIG+=no_charts CONFIG+=no_printsupport` | Compilation réussie. | Replis compilés sur Qt 5.15.15; pas une validation Qt 5.12.12 ou MinGW. |
| Avertissements de cette compilation | 3 occurrences : deux de dépréciation de `QButtonGroup::buttonClicked(int)` dans `src/ui/dialogues/dialogue_etiquette.cpp`, une fonction `charger(...)` inutilisée dans le chemin sans SVG (`src/ui/icones.cpp`). | Avertissements préexistants observés avant les seuls changements de commentaires/docs; non corrigés dans ce sprint, car cela demanderait de modifier du code exécutable. |
| `tests/tests.pro` | **651 réussites, 0 échec, 0 ignoré**, 47 totaux de classe QtTest. | Exécuté sur Qt 5.15.15; cette suite n’est pas l’ensemble des 26 exécutables. |
| `tests/tests_pastilles.pro` avec `CONFIG+=no_charts` | **48 réussites, 0 échec, 9 ignorés**, sur 9 exécutables dans le journal archivé. | Exécution antérieure à la dernière passe de revue des commentaires, sous Qt 5.15.15; les cas ignorés dépendent de Qt Charts absent de cet environnement. |
| Vérificateur de paquet Python | **10 tests réussis**; `py_compile` et `--help` réussis. | Exécuté après les dernières modifications de l’outil. Un dossier candidat et un ZIP sont également validés dans le livrable S17. |
| Build/launch de chaque projet de test | En attente. | À compléter avant de déclarer la matrice complète verte; les suites métier et pastilles ne prouvent pas les autres cibles. |
| Build avec Charts installé | Non vérifié localement. | Module absent de l’environnement; à faire sur kit Windows qui l’inclut. |
| `windeployqt`, pilote QSQLITE déployé, icône Windows | En attente. | Nécessitent la recette réelle Windows. |

Les journaux du build no-optional, de la suite métier et de la suite pastilles consignent des exécutions antérieures à la dernière passe de révision des commentaires. Après cette passe, une tentative de reconstruction n’a pas démarré : le Makefile appelle `/usr/lib/qt5/bin/qmake`, absent de l’environnement courant. Une comparaison lexicale actualisée des 251 fichiers C++/en-têtes/QMake modifiés, après retrait des commentaires, a trouvé zéro différence de jetons exécutables; le contenu CSS embarqué dans `theme.cpp` a aussi été comparé hors commentaires. Les directives non commentées des projets QMake sont inchangées. Ces contrôles attestent la préservation du code et des configurations, mais ne remplacent pas un rebuild final ni la recette Windows.

## Changements S17

- Ajout de `DEPENDANCES_PROFESSEUR.md` : modules, kits, compilation, déploiement, replis et matrice des 26 tests.
- Ajout de `LISEZ_MOI.md`; remplacement du guide MVP racine par un renvoi non ambigu.
- Ajout de `docs/CONTRIBUTIONS.md`, qui distingue rôles consignés et auteurs Git visibles sans transformer les comptes de commits en mesure de travail.
- Ajout de `outils/verifier_paquet.py` et de tests Python; le script vérifie dossiers et ZIP en liste blanche, bloque artefacts et chemins dangereux, repère les bases SQLite même renommées par leur signature, et exige les fichiers d’entrée essentiels.
- Mise à jour de `.gitignore` pour couvrir les binaires et variantes SQLite.
- Révision des commentaires des fichiers QMake d’assemblage afin d’expliquer les dépendances et les raisons de séparation à partir du comportement, plutôt que des numéros de fiches.

## À terminer lors de la recette Windows

1. Confirmer le SHA de `develop` local et vérifier qu’il correspond à la révision choisie pour la remise.
2. Installer/utiliser Qt 5.12.12 avec le MinGW associé; construire l’application et les 26 projets de tests recensés, en conservant les journaux et compteurs.
3. Construire les cibles avec Charts disponible, puis les cibles concernées avec `CONFIG+=no_charts`; exécuter le repli et contrôler le message affiché.
4. Vérifier SVG/PrintSupport présents et absents, SQLite/QSQLITE, les chemins avec espaces/accents et une installation Qt hors du chemin par défaut.
5. Exécuter `windeployqt`, copier vers un poste/répertoire de test ne dépendant pas du Qt de développement, lancer l’application et confirmer l’icône Windows.
6. **Fait localement** : préparer `livrables/S17/paquet_source/` et `paquet_source.zip`, les faire accepter par `outils/verifier_paquet.py`, extraire le ZIP temporairement et faire accepter le contenu extrait. Les sorties sont dans `livrables/S17/VERIFICATION_PAQUET.txt`. Cette preuve Linux ne remplace pas la vérification de la remise Windows finale.

Aucun de ces éléments Windows ne doit être marqué PASS avant son exécution par l’équipe sur la machine cible.
