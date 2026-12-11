# CashFlood

CashFlood est une application de gestion financière personnelle développée en C++ avec Qt Widgets. Elle conserve les données dans une base SQLite locale, gérée par le pilote Qt SQL `QSQLITE`.

## Fonctionnalités

L’application regroupe la gestion des comptes et transactions, les catégories et budgets, les récurrences, les objectifs d’épargne, les étiquettes, la recherche et l’analyse des dépenses. Elle propose aussi l’import/export de données, la sauvegarde et la restauration de la base ainsi que la génération de rapports. Les fonctions optionnelles et leurs replis sont décrits dans [`DEPENDANCES_PROFESSEUR.md`](DEPENDANCES_PROFESSEUR.md).

## Compiler et lancer

1. Installer Qt 5.12.12 avec le kit MinGW 7.3 32 bits et Qt Creator, ou configurer QMake et le compilateur correspondant.
2. Ouvrir `Cashflood.pro`, sélectionner le kit Qt correspondant, puis construire et lancer.
3. Consulter [`DEPENDANCES_PROFESSEUR.md`](DEPENDANCES_PROFESSEUR.md) pour les modules requis, la configuration sans Charts, la compilation en ligne de commande et le déploiement Windows.

Le dépôt doit également pouvoir être construit depuis un chemin de travail contenant des espaces ou des caractères accentués. Les répertoires de build sont à placer hors du code source.

## Tests et qualité

- Projet métier principal : `tests/tests.pro`.
- Projets de tests UI et ciblés : les 25 autres fichiers `.pro` de `tests/`.
- Contrôle qualité : `python outils/controle_qualite.py`.
- Tests du contrôleur de livraison : `python outils/test_verifier_paquet.py`.
- Vérification d’un dossier ou ZIP candidat : `python outils/verifier_paquet.py CHEMIN`.

Le dépôt contient actuellement 26 projets QMake sous `tests/`; leurs modules et leur portée sont inventoriés dans le guide des dépendances. Les résultats obtenus sur Linux ne remplacent pas la recette Windows 11 sous Qt 5.12.12.

## Arborescence principale

- `src/core/` : modèle métier, accès aux données et services.
- `src/ui/` : pages, fenêtres, dialogues et composants graphiques.
- `src/bonus/` : fonctionnalités additionnelles et leurs fichiers QMake.
- `resources/` : icônes et ressources embarquées, dont l’icône Windows.
- `tests/` : projets QMake et tests automatisés.
- `outils/` : contrôles qualité et de livraison.
- `docs/` : architecture, spécifications, conception, rapport et éléments de recette.

## Attribution et historique

Le dépôt est celui du Groupe 16 (IFRI/UAC). L’attribution des contributions est documentée dans [`docs/CONTRIBUTIONS.md`](docs/CONTRIBUTIONS.md), en distinguant les éléments déclarés dans le rapport du projet et les auteurs effectivement présents dans l’historique Git.
