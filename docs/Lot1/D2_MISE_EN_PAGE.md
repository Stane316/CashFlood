# Fiche D-2 — Mise en page : utiliser tout l'espace, hiérarchiser

> **Lot 1, fichier 4 sur 4** · Ca$hfl00d, groupe 16 · version 1.0 du 08/12/2026
> **Auteurs** : Kyrielle (barre de filtres, Budgets), Flavia (Comptes), Stane (tableau de bord, Réglages, barre d'état)
> **Durée estimée** : environ une demi-journée au total, répartie entre les auteurs
> **Prérequis** : **D-0** (variantes par propriété, police unique) et **D-1** (icône `Filtres`)

---

## 0. Rappel des directives

| Règle | Application dans cette fiche |
|---|---|
| R1 Zéro régression | La partie **A** (filtres repliables) est du code compilé et testé (4 tests ajoutés). Les parties **B** et **C** sont des **méthodes et des propositions** : chaque auteur les applique sur son écran, puis vérifie avec le protocole commun. |
| R3 `.ui` à leurs auteurs | **Aucun `.ui` n'est modifié par le code livré.** Les changements de `.ui` proposés au § 7 sont des **avenants en `diff`**, à appliquer par l'auteur du fichier. |
| R4 Couleurs | La barre de budget perd sa feuille locale colorée (§ 7.4). |
| R6 Honnêteté | Code de la partie A : injecté depuis les fichiers compilés. Code des parties B et C : **propositions non compilées ici**, signalées par 🟡. *Non testé ici* : Windows 11. |
| R9 Questions produit | Le renommage « Solde » → « Flux net » est **soumis à Stane** (§ 7.6), pas appliqué. |

Renvois : **Dossier 01**, exigences d'ergonomie des pages (lisibilité des listes) ; **Dossier 02**, § couche interface (pages et widgets) ; **Dossier 03**, § `.ui` et avenants ; fiches **U-2** (grille d'espacement des jetons) et **M5/M6** (barre de filtres d'origine).

---

## 1. Objectif

| Constat (le tien, sur le tableau de bord, et le mien, sur les autres pages) | Cible |
|---|---|
| « Le contenu est tassé en haut, tout le bas est libre » | Le contenu principal de chaque page **remplit la hauteur** ; le vide n'existe qu'en bas d'une liste courte |
| Transactions : moins d'une ligne de tableau visible en 1100×720 | Près de **4 lignes** visibles à la même taille de fenêtre (mesuré) |
| Hiérarchie plate : tout a la même importance | Un en-tête de page, des cartes, une zone principale qui s'étire |

La fiche a trois parties :

- **A. Code livré et testé** : barre de filtres repliable (Transactions).
- **B. La méthode** : les 6 causes d'une section tassée en haut, le diagnostic, les règles du produit. **C'est la partie qui règle ton tableau de bord.**
- **C. Les reprises écran par écran**, avec les avenants pour les `.ui`.

---

# PARTIE A — Filtres repliables (code livré, testé)

## 2. Le problème mesuré

`barre_filtres.ui` empile **quatre lignes** : texte, listes (compte, catégorie, type), dates, montants. Avec la carte de résumé et l'en-tête, il ne reste presque rien pour le tableau en 1100×720 : **moins d'une ligne visible**. C'est l'écran que le jury verra le plus.

**Solution** : la ligne de texte reste toujours visible ; les trois autres se replient derrière un bouton **« Filtres »** qui affiche le **nombre de critères actifs** (« Filtres · 2 »). Motif standard (GitHub, Linear, Notion).

**Contrainte** : `barre_filtres.ui` appartient à Kyrielle et n'est **pas** modifié. Le bouton est créé dans le code et inséré dans la ligne de texte existante.

## 3. Architecture

```
BarreFiltres (widget existant, M5/M6)
├── ligne_texte    : [ recherche…………… ] [Filtres · N] [Réinitialiser]   ← toujours visible
├── ligne_listes   : compte · catégorie · type                         ┐
├── ligne_dates    : du … au … · Ce mois · Mois dernier                 ├ repliées par défaut
└── ligne_montants : min … max …                                       ┘

Nouveaux membres :
  m_bouton_filtres                      QPushButton à bascule, créé par installer_bouton_filtres()
  filtres_avances_visibles() / definir_filtres_avances_visibles(bool)
  nombre_criteres_avances()             listes ≠ « Tous » + dates cochées + montants non vides
  mettre_a_jour_bouton_filtres()        libellé « Filtres » ou « Filtres · N »
```

Règles de comportement :

| Situation | Effet |
|---|---|
| Démarrage | Critères avancés **repliés** |
| Clic sur « Filtres » | Bascule ouvert / replié |
| Un critère avancé actif | Le bouton affiche « Filtres · N » même replié : l'utilisateur **sait** que la liste est filtrée |
| Montant illisible saisi | Les critères **s'ouvrent** pour montrer l'erreur (on ne cache jamais une erreur) |
| Réinitialiser | Le compteur revient à « Filtres » |

## 4. Le code

### 4.1 `src/ui/widgets/barre_filtres.h`

```diff
--- a/src/ui/widgets/barre_filtres.h
+++ b/src/ui/widgets/barre_filtres.h
@@ -21,6 +21,7 @@
 class ServiceCategorie;
 class ServiceCompte;
 class QLabel;
+class QPushButton;
 
 namespace Ui { class BarreFiltres; }
 
@@ -67,6 +68,12 @@
     // l'efface et rend la place au tableau.
     void afficher_erreur(const QString &message);
 
+    // Refonte D-2 : les criteres avances (listes, dates, montants) se replient derriere le
+    // bouton « Filtres », pour rendre la hauteur au tableau. La recherche texte reste
+    // toujours visible. Fermes au demarrage ; le bouton affiche le nombre de criteres actifs.
+    bool filtres_avances_visibles() const;
+    void definir_filtres_avances_visibles(bool est_visible);
+
 signals:
     // Emis quand la saisie est LISIBLE et a change : apres la pause de frappe pour le
     // texte, tout de suite pour le reste. Jamais quand un montant n'est pas un nombre.
@@ -78,6 +85,7 @@
     void sur_reinitialiser();
     void sur_ce_mois();
     void sur_mois_dernier();
+    void sur_bouton_filtres_bascule(bool est_ouvert);
     // Le seul endroit qui emet : il arrete la minuterie, relit les champs, et refuse
     // d'annoncer un filtre dont un montant est illisible.
     void emettre_filtre();
@@ -92,8 +100,16 @@
     // Construit le filtre a partir des champs. Rend false (avec *erreur) si un montant
     // est illisible : dans ce cas rien n'est annonce et le tableau garde son contenu.
     bool lire_filtre(FiltreTransactions *filtre, QString *erreur) const;
+    // Cree le bouton « Filtres » et l'insere sur la ligne de recherche (refonte D-2).
+    void installer_bouton_filtres();
+    // Nombre de criteres AVANCES renseignes (le texte n'en fait pas partie : il est visible).
+    int nombre_criteres_avances() const;
+    // « Filtres » ou « Filtres · 2 » : relu apres chaque changement de critere.
+    void mettre_a_jour_bouton_filtres();
 
     Ui::BarreFiltres *m_ui;
+    // Cree dans le code (et non dans barre_filtres.ui) : la refonte ne modifie aucun .ui.
+    QPushButton *m_bouton_filtres;
     ServiceCompte *m_comptes;
     ServiceCategorie *m_categories;
     // Retarde la recherche pendant la frappe : 4 lettres tapees vite = 1 seule recherche.
```

### 4.2 `src/ui/widgets/barre_filtres.cpp`

```diff
--- a/src/ui/widgets/barre_filtres.cpp
+++ b/src/ui/widgets/barre_filtres.cpp
@@ -11,6 +11,7 @@
 #include <QDate>
 #include <QDateEdit>
 #include <QLabel>
+#include <QLayout>
 #include <QLineEdit>
 #include <QPushButton>
 
@@ -31,6 +32,7 @@
                            QWidget *parent)
     : QWidget(parent)
     , m_ui(new Ui::BarreFiltres)
+    , m_bouton_filtres(new QPushButton(this))
     , m_comptes(comptes)
     , m_categories(categories)
     , m_erreur_de_saisie(false)
@@ -43,6 +45,8 @@
     Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
     Theme::appliquer_variante(m_ui->etiquette_resume, QStringLiteral("etiquetteSecondaire"));
     afficher_erreur(QString());
+
+    installer_bouton_filtres();
 
     remplir_listes();
     activer_dates();
@@ -82,6 +86,9 @@
     connect(m_ui->bouton_ce_mois, &QPushButton::clicked, this, &BarreFiltres::sur_ce_mois);
     connect(m_ui->bouton_mois_dernier, &QPushButton::clicked, this,
             &BarreFiltres::sur_mois_dernier);
+
+    definir_filtres_avances_visibles(false);
+    mettre_a_jour_bouton_filtres();
 }
 
 BarreFiltres::~BarreFiltres()
@@ -274,6 +281,7 @@
     m_erreur_de_saisie = false;
     afficher_erreur(QString());
     activer_dates();
+    mettre_a_jour_bouton_filtres();
 }
 
 void BarreFiltres::emettre_filtre()
@@ -281,13 +289,16 @@
     // Si une frappe est encore en attente, ce filtre-ci contient deja son texte : inutile
     // de laisser la minuterie emettre une seconde fois.
     m_minuterie_texte.stop();
+    mettre_a_jour_bouton_filtres();
 
     FiltreTransactions filtre;
     QString erreur;
     if (!lire_filtre(&filtre, &erreur)) {
         // Rien n'est annonce : le tableau garde son contenu, le message dit pourquoi.
+        // Le champ fautif est un montant : on ouvre les filtres pour qu'il soit visible.
         m_erreur_de_saisie = true;
         afficher_erreur(erreur);
+        definir_filtres_avances_visibles(true);
         return;
     }
 
@@ -355,3 +366,82 @@
     activer_dates();
     emettre_filtre();
 }
+
+// --- Refonte D-2 : criteres avances repliables ---------------------------------
+
+void BarreFiltres::installer_bouton_filtres()
+{
+    // Le bouton « Filtres » s'insere sur la ligne de recherche, juste avant
+    // « Reinitialiser ». Il est a bascule : enfonce = criteres avances visibles.
+    m_bouton_filtres->setObjectName(QStringLiteral("bouton_filtres"));
+    m_bouton_filtres->setCheckable(true);
+    m_bouton_filtres->setToolTip(tr("Afficher ou masquer les filtres par compte, catégorie, "
+                                    "type, date et montant"));
+    Composants::habiller_bouton(m_bouton_filtres, Composants::Variante::Secondaire,
+                                Icones::Nom::Filtres);
+    m_ui->ligne_texte->insertWidget(m_ui->ligne_texte->indexOf(m_ui->bouton_reinitialiser),
+                                    m_bouton_filtres);
+    connect(m_bouton_filtres, &QPushButton::toggled, this,
+            &BarreFiltres::sur_bouton_filtres_bascule);
+}
+
+bool BarreFiltres::filtres_avances_visibles() const
+{
+    return m_bouton_filtres->isChecked();
+}
+
+void BarreFiltres::definir_filtres_avances_visibles(bool est_visible)
+{
+    // Le bouton porte l'etat ; on le met a jour sans relancer sur_bouton_filtres_bascule.
+    {
+        const QSignalBlocker bloque(m_bouton_filtres);
+        m_bouton_filtres->setChecked(est_visible);
+    }
+
+    // Masquer TOUS les widgets d'une ligne fait disparaitre la ligne entiere : la disposition
+    // ne reserve plus de place pour elle. Les noms des lignes viennent de barre_filtres.ui.
+    const QList<QLayout *> lignes = { m_ui->ligne_listes, m_ui->ligne_dates,
+                                      m_ui->ligne_montants };
+    for (QLayout *ligne : lignes) {
+        for (int index = 0; index < ligne->count(); ++index) {
+            QLayoutItem *element = ligne->itemAt(index);
+            if (element->widget() != nullptr) {
+                element->widget()->setVisible(est_visible);
+            } else if (element->spacerItem() != nullptr) {
+                // Les ressorts de barre_filtres.ui ont 20 px de HAUTEUR : sans cela, une ligne
+                // aux widgets masques garderait 20 px de vide (mesure sur capture, D-2).
+                element->spacerItem()->changeSize(est_visible ? 40 : 0, est_visible ? 20 : 0,
+                                                  QSizePolicy::Expanding, QSizePolicy::Minimum);
+            }
+        }
+        ligne->invalidate();
+    }
+}
+
+void BarreFiltres::sur_bouton_filtres_bascule(bool est_ouvert)
+{
+    definir_filtres_avances_visibles(est_ouvert);
+}
+
+int BarreFiltres::nombre_criteres_avances() const
+{
+    // Lu sur les CHAMPS, pas sur filtre() : un montant illisible est quand meme une saisie
+    // que l'utilisateur doit retrouver en ouvrant les filtres.
+    int nombre = 0;
+    nombre += (m_ui->liste_deroulante_compte->currentIndex() > 0) ? 1 : 0;
+    nombre += (m_ui->liste_deroulante_categorie->currentIndex() > 0) ? 1 : 0;
+    nombre += (m_ui->liste_deroulante_type->currentIndex() > 0) ? 1 : 0;
+    nombre += m_ui->case_date_min->isChecked() ? 1 : 0;
+    nombre += m_ui->case_date_max->isChecked() ? 1 : 0;
+    nombre += m_ui->champ_montant_min->text().trimmed().isEmpty() ? 0 : 1;
+    nombre += m_ui->champ_montant_max->text().trimmed().isEmpty() ? 0 : 1;
+    return nombre;
+}
+
+void BarreFiltres::mettre_a_jour_bouton_filtres()
+{
+    const int nombre = nombre_criteres_avances();
+    // Le point median separe sans parentheses : « Filtres · 2 » se lit d'un coup d'oeil.
+    m_bouton_filtres->setText(nombre == 0 ? tr("Filtres")
+                                          : tr("Filtres · %1").arg(nombre));
+}
```

### 4.3 Lecture guidée

| Point | Pourquoi |
|---|---|
| `installer_bouton_filtres()` extrait du constructeur | Le constructeur dépassait la longueur maximale du Dossier 03 (règle LEN-01 du script qualité). |
| `insertWidget` **avant** `bouton_reinitialiser` | On retrouve l'index du bouton existant au lieu d'un index codé en dur : si Kyrielle réordonne la ligne, le code suit. |
| `QSignalBlocker` sur `setChecked` | Poser l'état du bouton par le code ne doit pas redéclencher le slot (boucle). |
| `spacerItem()->changeSize(0, 0, …)` sur les ressorts | **Bogue trouvé pendant la mise au point** : cacher les widgets ne suffit pas. Les ressorts horizontaux du `.ui` ont une hauteur de 20 px et gardent la ligne vivante : il restait ~50 px vides. Mettre leur taille à 0 quand la ligne est repliée, puis `invalidate()`, supprime ce vide. |
| Compteur basé sur `currentIndex() > 0` | L'entrée neutre (« Tous les comptes ») est en position 0 : c'est déjà garanti par le test existant `les_trois_listes_gardent_leur_entree_neutre_en_premier`. |
| Ouverture sur montant illisible | Le message d'erreur est dans la ligne des montants : la cacher reviendrait à masquer l'erreur. |

## 5. Les tests

```diff
--- a/tests/test_barre_filtres.cpp
+++ b/tests/test_barre_filtres.cpp
@@ -12,6 +12,9 @@
 //   widget. C'est ce fichier qui le voit désormais.
 // ----------------------------------------------------------------------------
 #include <QtTest>
+#include <QPushButton>
+#include <QLineEdit>
+#include <QCheckBox>
 
 #include <QComboBox>
 #include <QSignalSpy>
@@ -249,6 +252,57 @@
         QCOMPARE(liste_categories()->itemData(0).toInt(), 0);
         QCOMPARE(liste_categories()->itemText(0), QStringLiteral("Toutes les catégories"));
     }
+
+    // --- Refonte D-2 : criteres avances repliables ----------------------------------
+    // La barre n'est jamais affichee ici : on lit isHidden() (l'etat demande), pas
+    // isVisible() (qui exige une fenetre a l'ecran).
+
+    QPushButton *bouton_filtres() const
+    {
+        QPushButton *bouton = m_barre->findChild<QPushButton *>(QStringLiteral("bouton_filtres"));
+        Q_ASSERT(bouton != nullptr);
+        return bouton;
+    }
+
+    void les_criteres_avances_sont_replies_au_demarrage()
+    {
+        QVERIFY(!m_barre->filtres_avances_visibles());
+        QVERIFY(liste_comptes()->isHidden());
+        QVERIFY(m_barre->findChild<QLineEdit *>(QStringLiteral("champ_montant_min"))->isHidden());
+        // La recherche texte, elle, reste toujours disponible.
+        QVERIFY(!m_barre->findChild<QLineEdit *>(QStringLiteral("champ_texte"))->isHidden());
+        QCOMPARE(bouton_filtres()->text(), QStringLiteral("Filtres"));
+    }
+
+    void le_bouton_ouvre_puis_referme_les_criteres()
+    {
+        bouton_filtres()->click();
+        QVERIFY(m_barre->filtres_avances_visibles());
+        QVERIFY(!liste_comptes()->isHidden());
+        bouton_filtres()->click();
+        QVERIFY(liste_comptes()->isHidden());
+    }
+
+    void le_bouton_compte_les_criteres_actifs()
+    {
+        QVERIFY(m_serviceComptes->creer(QStringLiteral("Courant"), 0).est_succes());
+        m_barre->rafraichir_listes();
+        liste_comptes()->setCurrentIndex(1);
+        m_barre->findChild<QCheckBox *>(QStringLiteral("case_date_min"))->setChecked(true);
+        QCOMPARE(bouton_filtres()->text(), QStringLiteral("Filtres · 2"));
+
+        m_barre->reinitialiser();
+        QCOMPARE(bouton_filtres()->text(), QStringLiteral("Filtres"));
+    }
+
+    void un_montant_illisible_ouvre_les_criteres()
+    {
+        QLineEdit *minimum = m_barre->findChild<QLineEdit *>(QStringLiteral("champ_montant_min"));
+        minimum->setText(QStringLiteral("abc"));
+        emit minimum->editingFinished();
+        QVERIFY(m_barre->filtres_avances_visibles());
+        QVERIFY(!minimum->isHidden());
+    }
 };
 
 QTEST_MAIN(TestBarreFiltres)
```

| Test | Garantit |
|---|---|
| `les_criteres_avances_sont_replies_au_demarrage` | L'état initial |
| `le_bouton_ouvre_puis_referme_les_criteres` | La bascule dans les deux sens |
| `le_bouton_compte_les_criteres_actifs` | « Filtres · N » exact (crée un compte pour avoir une entrée sélectionnable) |
| `un_montant_illisible_ouvre_les_criteres` | On ne cache jamais une erreur |

**Vérifier** : `tests_ui` → **16 PASS / 0 échec** (12 PASS avant : 4 tests ajoutés ; QtTest compte aussi `initTestCase` et `cleanupTestCase`). Puis l'application en 1100×720, page Transactions : 3 à 4 lignes visibles au lieu de moins d'une. Capture : `captures/D2_transactions_avant_apres.png`.

---

# PARTIE B — La méthode (règle ton tableau de bord)

## 6. Pourquoi une section se tasse en haut et laisse le bas vide

Qt distribue la hauteur disponible entre les éléments d'une disposition selon **trois** informations : le **facteur d'étirement** (*stretch*) de chaque élément, sa **politique de taille** (*sizePolicy*) et ses **tailles min/max**. Si aucun élément ne demande l'espace en trop, Qt le donne aux ressorts, ou le laisse en bas. Six causes, dans l'ordre où je les rencontre le plus :

| # | Cause | Comment la reconnaître | Correctif |
|---|---|---|---|
| 1 | **Un `addStretch()` final** dans un `QVBoxLayout` | Le ressort aspire tout le surplus : le contenu reste collé en haut | Supprimer le ressort final **ou** donner un facteur à l'élément principal : `disposition->addWidget(principal, 1)` |
| 2 | **Aucun facteur d'étirement** sur la zone principale | Tout garde sa taille préférée ; le reste est vide | `addWidget(zone, 1)` ; pour plusieurs zones, des facteurs proportionnels (`2` et `1` pour un rapport 2/3 – 1/3) |
| 3 | **`QGridLayout` sans `setRowStretch`** | Les lignes de la grille gardent leur hauteur préférée | `grille->setRowStretch(ligne_des_graphiques, 1)` (et `setColumnStretch` pour la largeur) |
| 4 | **Politique `Fixed` ou `Preferred` en vertical** sur un graphique ou une liste | Le `QChartView` reste à sa taille préférée (~ 240 px) | `vue->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding)` |
| 5 | **`QScrollArea` sans `setWidgetResizable(true)`** | Le contenu garde sa taille d'origine dans la zone de défilement | `zone->setWidgetResizable(true)` |
| 6 | **`setMaximumHeight` / hauteur fixe** posée « pour que ça tienne » | La carte ne grandit jamais | Retirer la limite ; mettre un **minimum** raisonnable à la place |

### 6.1 Le diagnostic en 30 secondes (temporaire, **jamais commité**)

Dans `main.cpp`, juste après `Theme::appliquer(...)` :

```cpp
// DEBOGAGE MISE EN PAGE — a retirer avant le commit
application.setStyleSheet(application.styleSheet()
                          + QStringLiteral("* { border: 1px dashed red; }"));
```

Chaque widget est entouré de pointillés rouges : on **voit** qui occupe quoi, où sont les marges, quelle boîte ne grandit pas. Retirer la ligne avant le commit (`git diff src/main.cpp` doit être vide).

### 6.2 Les règles de mise en page du produit

| Règle | Valeur | Pourquoi |
|---|---|---|
| Marges d'une page | `Jetons::Espace::xxl` (32 px) | Respiration constante d'une page à l'autre |
| Espace entre blocs / cartes | `Jetons::Espace::xl` (24 px) | Les cartes forment un groupe lisible |
| Marge interne d'une carte | `Jetons::Espace::l` (16 px) | Déjà posée par `Composants::carte` (C1) |
| En-tête de page | Titre `titrePage` + sous-titre `sousTitrePage`, puis actions à droite, **hauteur naturelle** (facteur 0) | Les variantes existent depuis D-0 |
| Rangée d'indicateurs (tuiles) | Facteur 0, tuiles de même largeur (`addWidget(tuile, 1)` dans le `QHBoxLayout`) | Lecture « d'un coup d'œil » |
| **Zone principale** (tableau, graphiques) | **Facteur 1**, politique `Expanding` | C'est elle qui prend le surplus |
| Hauteur minimale d'un graphique | 220 px | En dessous, les étiquettes se chevauchent |
| Plusieurs graphiques | Grille 2 colonnes, `setColumnStretch(0,1)`, `setColumnStretch(1,1)`, `setRowStretch` sur chaque ligne de graphiques | Partage égal, remplit la hauteur |
| Fenêtre trop petite | La page entière dans une `QScrollArea` (`widgetResizable`) **seulement** si la hauteur minimale cumulée dépasse ~ 700 px | Rien n'est jamais rogné |

> Valeurs lues dans `src/ui/jetons.h` (grille de U-2 : `xs` 4, `s` 8, `m` 12, `l` 16, `xl` 24, `xxl` 32 px).

### 6.3 Modèle de tableau de bord qui remplit la hauteur 🟡

Proposition **non compilée ici** (je n'ai pas ton code du tableau de bord) : adapte les noms à tes widgets.

```cpp
// Squelette : en-tete (0) / tuiles (0) / grille de graphiques (1) / bas (0)
auto *page = new QVBoxLayout(this);
page->setContentsMargins(Jetons::Espace::xxl, Jetons::Espace::xxl,
                         Jetons::Espace::xxl, Jetons::Espace::xxl);
page->setSpacing(Jetons::Espace::xl);

page->addLayout(construire_en_tete(), 0);        // titre + sous-titre + actions
page->addLayout(construire_tuiles(), 0);         // solde, revenus, depenses, epargne

auto *grille = new QGridLayout;
grille->setSpacing(Jetons::Espace::xl);
grille->addWidget(carte_repartition, 0, 0);      // camembert
grille->addWidget(carte_evolution,   0, 1);      // courbe du mois
grille->addWidget(carte_budgets,     1, 0);      // budgets les plus consommes
grille->addWidget(carte_dernieres,   1, 1);      // dernieres transactions
grille->setColumnStretch(0, 1);
grille->setColumnStretch(1, 1);
grille->setRowStretch(0, 3);                     // les graphiques prennent plus de hauteur
grille->setRowStretch(1, 2);
page->addLayout(grille, 1);                      // ← LA ligne qui remplit le bas

// Dans chaque carte de graphique :
vue_graphique->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
vue_graphique->setMinimumHeight(220);
// et PAS de addStretch() a la fin de la carte ni de la page
```

**Vérifier** : agrandir la fenêtre en plein écran : les graphiques **grandissent**, il n'y a plus de bande vide en bas. Réduire à 1100×720 : rien n'est rogné, les légendes restent lisibles.

**Police des graphiques** : avec D-0, `QApplication::font()` est la police du produit. Si tes graphiques fixent encore une police (`QFont("Arial", 9)`), remplace-la par `QFont police = QApplication::font(); police.setPixelSize(Jetons::Typo::petit);` (`Typo::petit` = 13 px, `Typo::base` = 14 px).

---

# PARTIE C — Reprises écran par écran

## 7. Liste des reprises

| # | Écran | Auteur | Nature | Gain |
|---|---|---|---|---|
| 7.1 | Transactions | Kyrielle | ✅ Fait (partie A) | Tableau utilisable |
| 7.2 | Tableau de bord | Stane | 🟡 Méthode § 6.3 | Remplit la hauteur |
| 7.3 | Comptes | Flavia | 🟡 Rangée de tuiles d'indicateurs | Hiérarchie |
| 7.4 | Budgets | Kyrielle | 🟡 Barre sans feuille locale + étirement | Thème sombre correct |
| 7.5 | Réglages | Stane | 🟡 Avenant `.ui` : texte « fiche M8 » | Plus de texte interne visible |
| 7.6 | Transactions (résumé) | Stane | ❓ Question produit « Solde » → « Flux net » | Cohérence |
| 7.7 | Barre d'état | Stane | 🟡 Plus de chemin de base visible | Propreté |
| 7.8 | Tableau des transactions | Kyrielle | 🟡 Police du modèle | Police unique |

### 7.3 Comptes — rangée d'indicateurs 🟡 (Flavia)

Aujourd'hui le total est une seule étiquette `soldeTotal` au-dessus de la liste. Proposition : une rangée de trois tuiles au-dessus de la liste des cartes de comptes.

```
┌─────────────┐ ┌─────────────┐ ┌─────────────┐
│ Solde total │ │ Comptes     │ │ Ce mois     │
│ 1 245 000 F │ │ 3           │ │ +82 500 F   │
└─────────────┘ └─────────────┘ └─────────────┘
[ liste des comptes (facteur 1) ................................ ]
```

Chaque tuile : `Composants::carte`, un `QLabel` en `etiquetteSecondaire` (libellé) et un en `soldeTotal` (valeur). Dans un `QHBoxLayout`, `addWidget(tuile, 1)` pour trois largeurs égales. La liste en dessous reçoit le facteur 1. Si la rangée doit entrer dans `page_comptes.ui`, l'avenant en `diff` sera rédigé **avec Flavia** après lecture de la version actuelle du `.ui` (je n'en ai que la version du 7/12).

### 7.4 Budgets — barre de progression 🟡 (Kyrielle)

**Problème** (`page_budgets.cpp`, autour de la ligne 257) : la couleur de la barre est **copiée** dans une feuille locale (`barre->setStyleSheet("QProgressBar::chunk { background-color: … }")`). Elle ne changera pas avec le thème (R4).

**Correctif proposé** : une propriété `niveau` et trois règles dans la feuille globale.

```cpp
// page_budgets.cpp — remplace le bloc setStyleSheet
const QString niveau = progression.est_depasse() ? QStringLiteral("depasse")
                       : (pourcentage >= SEUIL_ALERTE ? QStringLiteral("alerte")
                                                      : QStringLiteral("normal"));
barre->setProperty("niveau", niveau);
Theme::repolir(barre);
```

```css
/* theme.cpp — a la fin du bloc VARIANTES */
QProgressBar[niveau="normal"]::chunk  { background-color: @positif; }
QProgressBar[niveau="alerte"]::chunk  { background-color: @avertissement; }
QProgressBar[niveau="depasse"]::chunk { background-color: @negatif; }
```

L'étiquette « 113 % — dépassé » est conservée : la couleur seule ne suffit pas (daltonisme), comme le dit déjà le commentaire du code.

**Étirement** : l'en-tête de la page Budgets (période et boutons) doit avoir le facteur 0 et le tableau des budgets le facteur 1 (cause 2 du § 6).

**Test proposé** (`tests_ui`) : poser un budget dépassé, vérifier `barre->property("niveau") == "depasse"` et `barre->styleSheet().isEmpty()`.

### 7.5 Réglages — texte interne visible 🟡 (Stane, auteur du `.ui`)

`page_reglages.ui`, ligne 187, affiche à l'utilisateur : « Ces deux actions figureront aussi dans le menu Fichier (**fiche M8**), avec leurs raccourcis. » Un jury lira « fiche M8 » comme une trace de travail.

Avenant :

```diff
--- a/src/ui/pages/page_reglages.ui
+++ b/src/ui/pages/page_reglages.ui
@@ -184,7 +184,7 @@
    <item>
     <widget class="QLabel" name="etiquette_note">
      <property name="text">
-      <string>Ces deux actions figureront aussi dans le menu Fichier (fiche M8), avec leurs raccourcis.</string>
+      <string>Ces deux actions sont aussi dans le menu Fichier, avec leurs raccourcis clavier.</string>
      </property>
      <property name="wordWrap">
       <bool>true</bool>
```

> Vérifie que les actions sont **bien** dans le menu Fichier dans ta version actuelle ; sinon, supprime simplement l'étiquette.

### 7.6 « Solde » → « Flux net » ❓ (question produit, non appliquée)

Le résumé des Transactions affiche « Solde » = revenus − dépenses **de la sélection**. Sur la page Comptes, « solde » veut dire l'argent disponible sur un compte. Deux sens pour un même mot : un jury peut le relever. **Proposition** : « Flux net » (ou « Différence »). Une seule chaîne dans `page_transactions.cpp`. **À valider par toi (D-SOLDE).**

### 7.7 Barre d'état 🟡 (Stane)

`fenetre_principale.cpp` (vers la ligne 362) affiche le **chemin complet** de la base dans la barre d'état en permanence. Utile au débogage, inutile à l'utilisateur, et il expose l'arborescence de la machine pendant la démo. Proposition : n'afficher que le **nom de fichier** (`QFileInfo(chemin).fileName()`), et le chemin complet en **infobulle** (`setToolTip`). Le cas « Base indisponible » garde le chemin complet : là, c'est une information utile.

### 7.8 Police du modèle de transactions 🟡 (Kyrielle)

`modele_transactions.cpp`, ligne 107 : `QFont police;` pour mettre les montants en semi-gras. Avec D-0, `QFont()` vaut la police du produit : **c'est déjà corrigé** par `QApplication::setFont`. Pour rendre l'intention explicite et ne pas dépendre d'un effet de bord :

```cpp
QFont police = QApplication::font();     // + #include <QApplication>
police.setWeight(QFont::DemiBold);
```

**Gain annexe possible** : hauteur de ligne de 48 → 40 px. Elle est fixée **dans `composants.cpp`** (lignes 105 et 177 : `Espace::xxl + Espace::l`), donc pour tous les tableaux : passer à `Espace::xxl + Espace::s` (40 px) donne une ligne de plus visible partout. À juger visuellement : 40 px reste au-dessus du minimum de confort pour un clic.

---

## 8. Critères de sortie

| # | Critère | Résultat ici |
|---|---|---|
| 1 | Partie A : compilation 0 avertissement, `tests_ui` 16/0, `tests` 423/0 | ✅ (Qt 5.15, Linux) |
| 2 | Transactions en 1100×720 : au moins 3 lignes visibles | ✅ (capture) |
| 3 | Tableau de bord en plein écran : pas de bande vide en bas | ⏳ à vérifier par Stane |
| 4 | `grep -rn "setStyleSheet" src/ui/pages` ne renvoie plus de couleur | ⏳ après 7.4 |
| 5 | Plus aucun texte « fiche » visible dans l'interface | ⏳ après 7.5 (`grep -rn "fiche" src/ui --include=*.ui`) |
| 6 | Le diagnostic `* { border: 1px dashed red }` n'est **pas** commité | ⏳ `git log -p \| grep "dashed red"` vide |
| 7 | Windows 11 | ⏳ *non testé ici* |

## 9. Pièges

| Piège | Symptôme | Parade |
|---|---|---|
| Cacher des widgets sans réduire les ressorts | Bande vide à la place de la ligne cachée | `changeSize(0,0,…)` puis `invalidate()` (partie A) |
| Ajouter un facteur 1 à **deux** éléments concurrents sans le vouloir | Partage 50/50 inattendu | Un seul élément principal par niveau |
| `setMinimumHeight` trop grand sur les graphiques | La fenêtre ne peut plus descendre à 720 px | 220 px maximum, sinon `QScrollArea` |
| Modifier un `.ui` d'un autre | Conflit et règle R3 violée | Avenant en `diff` à son auteur |
| Commiter le diagnostic rouge | Bordures rouges pendant la démo | Critère 6 |

## 10. Commit (partie A)

```bash
git add src/ui/widgets/barre_filtres.h src/ui/widgets/barre_filtres.cpp tests/test_barre_filtres.cpp
git commit -m "D-2 : filtres avances repliables avec compteur de criteres actifs"
```
