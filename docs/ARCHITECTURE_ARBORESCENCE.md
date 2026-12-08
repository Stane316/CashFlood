# Arborescence du depot — ou va quoi

Decision du 08/12/2026. Elle ne change aucun comportement du produit : elle remet le code a sa
place. Le declencheur est simple : `docs/` contenait quatre fichiers de code (`.cpp` et `.pro`),
et le module d'export CSV (bonus BO-2) allait naitre dans `src/core/`, alors que l'architecture
prevoit `src/bonus/` depuis le premier jour.

## La regle, en une phrase

**`docs/` ne contient que de la documentation.** Tout ce qui s'execute — code produit, outils,
scripts differes — vit sous `src/` ou `outils/`, et tout ce qui verifie vit sous `tests/`.

## Le tableau

| Dossier | Contenu | Ce qu'on n'y met JAMAIS |
|---|---|---|
| `src/core/` | le coeur : modele, depots, services, formatage. Aucune dependance a QtWidgets | du code d'interface, des outils |
| `src/ui/` | l'interface : fenetre, pages, dialogues, widgets, theme | des regles metier, du SQL |
| `src/bonus/` | les fonctionnalites additionnelles, **une par sous-dossier** avec son `.pri` | du code du MVP |
| `src/outils/` | les **outils Qt du projet** : banc de mesure et de captures, pilote de recette | du code du produit |
| `outils/` | les **scripts d'assurance qualite** (Python), hors produit | du code C++ |
| `tests/` | les tests automatises (`tests.pro`, `tests_ui.pro`, `tests_dock.pro`, …) | du code de production |
| `docs/recette/sorties_pilote/` | les **sorties texte** du pilote (preuves de recette) | du code |
| `docs/` | **uniquement** de la documentation : `.md`, `.pdf`, `.docx`, `.txt`, et les captures `.png` qui servent de preuve | `.cpp`, `.h`, `.pro`, `.pri`, `.py`, `.sh` |

## Ce qui a bouge le 08/12/2026

| Avant | Apres | Pourquoi |
|---|---|---|
| `docs/design/outils/captures_ecrans.{cpp,pro}` | `src/outils/banc_design/captures_ecrans.{cpp,pro}` | un banc de mesure est un programme, pas un document |
| `docs/recette/PILOTE/pilote.{cpp,pro}` | `src/outils/pilote_recette/pilote.{cpp,pro}` | le pilote qui deroule la recette est un programme |
| — | `src/bonus/export_csv/` (S10a) | BO-2 est un bonus : sa place est dans `src/bonus/` |

Les dossiers `docs/design/outils/` et `docs/recette/PILOTE/` n'existent plus : le second est
devenu `docs/recette/sorties_pilote/`, qui ne garde que les SORTIES texte du pilote (des
preuves, donc de la documentation). Les captures
produites restent dans `docs/design/captures/` et `docs/recette/captures/` : ce sont des images,
donc de la documentation.

## Consequences pratiques

- **Les chemins relatifs des outils ne changent pas** : `docs/design/outils/` et
  `src/outils/banc_design/` sont a la meme profondeur (trois niveaux sous la racine), donc
  `include($$PWD/../../..)` continue de pointer sur la racine du depot. C'est verifie par la
  compilation des deux outils apres le deplacement.
- **Rien n'entre dans `Cashflood.pro`** : les outils se compilent a part, comme avant. Le produit
  reste a 0 erreur / 0 avertissement.
- **Le pilote et le banc suivent les memes `.pri`** (`core.pri`, `ui.pri`, `bonus.pri`) : ils
  compilent donc automatiquement les bonus, sans ligne a ajouter quand un bonus apparait.

## La regle pour les bonus suivants

`src/bonus/bonus.pri` le dit deja : chaque bonus retenu ajoute **une** ligne
`include($$PWD/<nom>/<nom>.pri)`. Un bonus qui demanderait un module Qt optionnel doit passer par
`qtHaveModule(...)` — jamais de dependance obligatoire (risque R-2 du Dossier 01 : le poste du
professeur n'aura peut-etre pas Qt Charts).
