# Dépendances et compilation de CashFlood

Ce guide décrit l’état du dépôt `develop` au commit `8180c2d6d75794dfd93693b5fb8ca4d7a8fd7eb4`. Il vise une compilation reproductible de CashFlood sous **Windows 11**, avec **Qt 5.12.12**, **QMake** et le kit **MinGW 7.3 32 bits** utilisé par le cours. Les vérifications Linux mentionnées en fin de document ne remplacent pas une recette sur ce kit Windows.

## 1. Outils à installer

Dans l’installateur Qt, installer une distribution Qt **5.12.12 compatible avec le compilateur choisi**, Qt Creator, QMake et le compilateur MinGW qui accompagne cette distribution. Pour le kit du cours, choisir le kit MinGW 7.3 32 bits et ses outils (`mingw32-make`, compilateur et runtime). Ne pas mélanger les bibliothèques Qt d’un kit 32 bits et d’un compilateur 64 bits.

Le projet utilise C++11. La compilation ne nécessite ni CMake ni paquet tiers Python. Python 3 n’est nécessaire que pour les contrôles facultatifs des outils de livraison.

## 2. Modules Qt réellement employés

| Module | Statut | Rôle |
|---|---|---|
| Qt Core | requis | Types, dates, fichiers, signaux et slots. |
| Qt Gui | requis | Images, peinture, police et ressources graphiques. |
| Qt Widgets | requis | Fenêtres, pages, tableaux et dialogues. |
| Qt Sql | requis | Accès à la base locale via le pilote `QSQLITE`. |
| Qt Test | requis pour les tests | Exécuter les suites QtTest; non requis pour lancer l’application. |
| Qt Charts | facultatif | Graphiques du tableau de bord. Si absent, la compilation doit réussir et l’interface annonce que les graphiques ne sont pas disponibles. `CONFIG+=no_charts` force le repli même si le module est installé. |
| Qt Svg | facultatif | Rendu des icônes SVG embarquées. Sans le module, l’application conserve les tracés de repli dessinés avec QPainter. |
| Qt PrintSupport | facultatif | Export PDF. Sans le module, l’export fournit un document HTML autonome. `CONFIG+=no_printsupport` force ce repli. |

Les modules optionnels sont testés avec `qtHaveModule(...)` dans les fichiers `.pri`; ils ne sont pas ajoutés aveuglément à `QT`. Les choix de compilation sont dans `src/ui/graphiques/graphiques.pri`, `src/ui/icones_svg.pri` et `src/ui/ui.pri`.

Le pilote SQL SQLite doit être disponible à l’exécution. Les paquets Qt usuels pour Windows l’incluent avec Qt Sql, mais vérifier la présence de `sqldrivers/qsqlite.dll` dans le kit et son déploiement à côté de l’application. La base est créée dans le répertoire de données utilisateur de Qt; elle ne doit pas être copiée dans l’archive de remise.

## 3. Ouvrir et compiler avec Qt Creator

1. Ouvrir `Cashflood.pro` depuis le dépôt.
2. Sélectionner le kit **Desktop Qt 5.12.12 MinGW 32-bit** dont le compilateur correspond à Qt.
3. Configurer le projet dans un répertoire de compilation séparé du code source.
4. Construire puis lancer l’application.
5. Pour vérifier les replis, ouvrir **Projets → Build → Build Steps → qmake**, ajouter `CONFIG+=no_charts` ou `CONFIG+=no_printsupport`, puis exécuter **Run qmake** avant de reconstruire. Enlever ces options pour revenir à la configuration normale.

Ne pas conclure qu’une compilation Windows est réussie à partir d’une compilation Linux ou de la seule génération du Makefile.

## 4. Compilation en ligne de commande sous Windows

La procédure ci-dessous laisse Qt à n’importe quel emplacement. Définir les chemins correspondant à l’installation réellement choisie; les guillemets permettent les espaces et caractères accentués dans les chemins.

```powershell
$QtBin = 'D:\Outils de développement\Qt\5.12.12\mingw73_32\bin'
$MingwBin = 'D:\Outils de développement\Qt\Tools\mingw730_32\bin'
$Project = (Resolve-Path '.\Cashflood.pro').Path
$Build = Join-Path $env:TEMP 'CashFlood - compilation Qt 5.12.12'
New-Item -ItemType Directory -Force -Path $Build | Out-Null
$env:Path = "$QtBin;$MingwBin;$env:Path"

Push-Location $Build
try {
    & (Join-Path $QtBin 'qmake.exe') $Project 'CONFIG+=release'
    if ($LASTEXITCODE -ne 0) { throw 'Échec de qmake pour l’application.' }
    & (Join-Path $MingwBin 'mingw32-make.exe') '-j4'
    if ($LASTEXITCODE -ne 0) { throw 'Échec de compilation de l’application.' }
} finally {
    Pop-Location
}
```

Pour compiler sans Charts et sans PrintSupport, remplacer l’argument QMake par :

```powershell
'CONFIG+=release' 'CONFIG+=no_charts' 'CONFIG+=no_printsupport'
```

`qmake -query QT_VERSION` permet de vérifier la version de Qt utilisée. `qmake -query QT_INSTALL_PREFIX` indique la racine active du kit. Vérifier également que `where.exe mingw32-make` et `where.exe g++` désignent les exécutables associés à ce kit.

## 5. Projets de tests recensés

Le dépôt courant contient **26 fichiers `.pro` dans `tests/`**. Ils ne sont pas 26 versions d’une seule suite : il y a une suite métier agrégée, des projets UI autonomes et des cibles focalisées qui isolent les tests ayant leur propre `main()` ou des dépendances d’interface. Le nombre « huit suites » présent dans certains anciens documents correspond à un état historique et n’est pas un inventaire fiable du dépôt courant.

| Projet QMake | Cible | Portée / modules principaux |
|---|---|---|
| `tests/tests.pro` | `tests` | Suite métier agrégée; Core, Sql, Test. Exclut les tests Widgets. |
| `tests/tests_analyseur.pro` | `tests_analyseur` | Analyseur de saisie; Core, Test. |
| `tests/tests_calendrier_thermique.pro` | `tests_calendrier_thermique` | Calendrier thermique; Gui, Widgets, Sql, Test. |
| `tests/tests_demo.pro` | `tests_demo` | Interface du profil de démonstration; couche UI complète. |
| `tests/tests_deselection.pro` | `tests_deselection` | Sélection/désélection de listes; Widgets, Sql, icônes. |
| `tests/tests_dock.pro` | `tests_dock` | Navigation et dock; Widgets, Sql, icônes. |
| `tests/tests_etiquettes.pro` | `tests_etiquettes` | Étiquettes et dialogues de transaction; Widgets, Sql. |
| `tests/tests_finalisation_accueil.pro` | `tests_finalisation_accueil` | Finalisation de l’accueil; couche UI complète. |
| `tests/tests_icones.pro` | `tests_icones` | Icônes et ressources; Widgets, Sql. |
| `tests/tests_mesure_accueil_ux.pro` | `tests_mesure_accueil_ux` | Mesures de l’accueil; Gui, Widgets, Sql. |
| `tests/tests_mise_en_page.pro` | `tests_mise_en_page` | Mise en page de la fenêtre et des pages; couche UI complète. |
| `tests/tests_montants.pro` | `tests_montants` | Saisie et affichage des montants; Widgets, Sql. |
| `tests/tests_palette.pro` | `tests_palette` | Palette de commandes; couche UI complète. |
| `tests/tests_pastilles.pro` | `tests_pastilles` | Pastilles, modèles et graphiques; Widgets, Sql; Charts conditionnel. |
| `tests/tests_s10_ui.pro` | `tests_s10_ui` | Parcours d’analyse UI; couche UI complète. |
| `tests/tests_s12_ui.pro` | `tests_s12_ui` | Saisie rapide UI; couche UI complète. |
| `tests/tests_s14_ui.pro` | `tests_s14_ui` | Import/restauration UI; couche UI complète. |
| `tests/tests_s15_ui.pro` | `tests_s15_ui` | Dialogue des récurrences; Widgets, Sql. |
| `tests/tests_s16_rapport.pro` | `tests_s16_rapport` | Rapport PDF/HTML; Gui, Widgets, Sql; PrintSupport conditionnel. |
| `tests/tests_s19_undo.pro` | `tests_s19_undo` | Annulation/rétablissement UI; couche UI complète. |
| `tests/tests_s20_accueil.pro` | `tests_s20_accueil` | Tests de l’accueil; couche UI complète. |
| `tests/tests_solde.pro` | `tests_solde` | Affichage du solde; Widgets, Sql. |
| `tests/tests_theme.pro` | `tests_theme` | Thème et apparence; Core, Widgets, Test. |
| `tests/tests_toast.pro` | `tests_toast` | Notifications; Widgets, Sql, icônes. |
| `tests/tests_toast_lecture.pro` | `tests_toast_lecture` | Lecture des notifications; Widgets, Sql, icônes. |
| `tests/tests_ui.pro` | `tests_ui` | Tests UI ciblés; Widgets, Sql, icônes. |

Pour chaque projet, créer un dossier de build propre, lancer QMake sur le `.pro` concerné, compiler, puis exécuter le binaire produit. Dans Qt Creator, ouvrir chaque `.pro` et choisir le même kit. La suite `tests/tests.pro` se construit et s’exécute séparément; elle ne remplace pas les projets UI dédiés. Pour une vérification de non-régression complète, construire et exécuter les 26 cibles recensées, puis refaire au minimum les cibles qui incluent `graphiques.pri` ou `ui.pri` avec `CONFIG+=no_charts`.

Les suites Qt Widgets nécessitent un environnement graphique Windows normal. Si une suite est exécutée dans une session automatisée sans écran, vérifier que le plug-in de plateforme Qt `offscreen` est installé avant de définir `QT_QPA_PLATFORM=offscreen`.

## 6. Déploiement de l’application

Après une compilation Release réussie, lancer `windeployqt` fourni par **le même kit Qt** sur l’exécutable généré. Par exemple :

```powershell
$QtBin = 'D:\Outils de développement\Qt\5.12.12\mingw73_32\bin'
$Exe = (Resolve-Path "$Build\Cashflood.exe").Path
& (Join-Path $QtBin 'windeployqt.exe') '--release' '--compiler-runtime' '--no-translations' $Exe
if ($LASTEXITCODE -ne 0) { throw 'Échec de windeployqt.' }
```

Contrôler que le dossier contient l’exécutable, les DLL Qt nécessaires, les plug-ins de plateforme Qt et le plug-in SQL `sqldrivers/qsqlite.dll`. Ne pas ajouter les outils de compilation, `.pro.user`, `.git`, les Makefiles ni une base de données utilisateur. Copier ensuite le dossier déployé vers un emplacement vierge, couper l’accès au répertoire Qt si possible, et lancer l’application pour vérifier le chargement autonome. **La commande `windeployqt` seule ne constitue pas une preuve de recette.**

## 7. Contrôle du contenu de livraison

Le contrôle en liste blanche est fourni par `outils/verifier_paquet.py`. Il accepte un dossier candidat ou un ZIP et refuse notamment `.git`, les exécutables/DLL, les objets de compilation, les dossiers `build*`, les fichiers `.pro.user`, les bases SQLite et leurs journaux, les patches et les fichiers absents de la liste blanche. En plus des extensions de base et de journal courantes, il repère l’en-tête d’une base SQLite même si le fichier a été renommé avec une extension autorisée.

```powershell
python outils\test_verifier_paquet.py
python outils\verifier_paquet.py 'C:\Chemin avec espaces\Groupe_16'
python outils\verifier_paquet.py 'C:\Chemin avec espaces\Groupe_16.zip'
```

Le paquet doit être préparé dans un répertoire de staging propre, **sans le dossier `.git`**. Une archive imbriquée de design historique (`docs/Lot1/Lot1_Refonte_Design.zip`) est exclue : le contrôleur ne prétend pas inspecter récursivement une archive interne.

## 8. Vérifications locales et limites de preuve

Au moment de cette mise à jour, l’analyse locale a été exécutée sur Debian 13 x86-64 avec Qt **5.15.15** et GCC 14.2; le système ne dispose pas des modules Qt Svg ni Qt Charts et n’est pas une machine Windows. Une compilation locale de l’application avec `CONFIG+=no_charts CONFIG+=no_printsupport` a réussi. La suite métier `tests/tests.pro` a rendu **651 réussites, 0 échec et 0 ignoré** sur Qt 5.15.15.

Cette vérification n’établit pas la compatibilité réelle avec Qt 5.12.12/MinGW 7.3, le rendu de l’icône Windows, le comportement visuel du repli Charts, la présence du plug-in SQLite dans un paquet `windeployqt`, ni le lancement depuis un poste Windows vierge. Ces éléments doivent être consignés après exécution effective sur Windows 11; aucune preuve Windows ne doit être déduite des résultats Linux.
