// ----------------------------------------------------------------------------
// composants.cpp
// Role : implementation de composants.h.
// Module : M8-U, lots U-2 et U-4   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "composants.h"

#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QApplication>
#include <QComboBox>
#include <QHash>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QHeaderView>
#include <QMessageBox>
#include <QPointer>
#include <QItemSelectionModel>
#include <QPushButton>
#include <QTableView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVector>

#include "core/modele/palette_categories.h"
#include "ui/jetons.h"
#include "ui/theme.h"

QPixmap Composants::pastille_categorie(const QString &couleur, int taille)
{
    // Taille demandee, bornee : en dessous de 8 px le cercle vide ne se distingue plus d'une
    // tache, et au-dela de 24 px la pastille vole la place du texte dans une ligne de tableau.
    const int cote = (taille < 8 || taille > 24) ? 12 : taille;

    QPixmap pastille(cote, cote);
    pastille.fill(Qt::transparent);

    QPainter peintre(&pastille);
    peintre.setRenderHint(QPainter::Antialiasing, true);

    // Le trait fait 1,5 px et on retire un demi-trait de chaque cote : a 1 px, le cercle des
    // categories sans couleur disparait presque sur un ecran dense.
    const qreal marge = 0.75;
    const QRectF disque(marge, marge, cote - 2 * marge, cote - 2 * marge);

    if (PaletteCategories::est_valide(couleur)) {
        peintre.setPen(Qt::NoPen);
        peintre.setBrush(QColor(PaletteCategories::normaliser(couleur)));
    } else {
        // CO-10 : cerclée et vide. Le trait prend la teinte neutre du noyau -- aucune couleur
        // ecrite en dur ici (RT-02, CO-12).
        peintre.setBrush(Qt::NoBrush);
        peintre.setPen(QPen(QColor(PaletteCategories::neutre()), 1.5));
    }
    peintre.drawEllipse(disque);
    peintre.end();

    return pastille;
}

namespace
{
// ---------------------------------------------------------------------------
// Le suivi des boutons habilles (Lot 1, sprint 02).
//
// Un QIcon garde les couleurs qu'on lui a donnees au moment ou on l'a construit :
// changer de theme ne le repeint pas tout seul. Pour que « les icones deja posees
// soient refaites » (critere 5 de la fiche), il faut donc savoir QUELS boutons ont
// ete habilles, et avec quoi, puis les re-habiller.
//
// QPointer, jamais un pointeur nu : un dialogue detruit laisse une entree nulle,
// pas une entree qui plante. C'est le piege que la fiche du sprint signale (une
// lambda sans objet contexte plante apres la destruction d'un dialogue) ; ici il
// n'y a ni lambda ni objet ephemere : un objet statique, un signal, un slot.
// ---------------------------------------------------------------------------
struct BoutonSuivi
{
    QPointer<QPushButton> bouton;
    Composants::Variante variante;
    Icones::Nom icone;
};

QVector<BoutonSuivi> &boutons_suivis()
{
    static QVector<BoutonSuivi> liste;
    return liste;
}

class Rabatteur : public QObject
{
    Q_OBJECT

public slots:
    void rafraichir()
    {
        // Copie de la liste : habiller_bouton() la met a jour pendant le parcours.
        const QVector<BoutonSuivi> instantane = boutons_suivis();
        for (const BoutonSuivi &suivi : instantane) {
            if (!suivi.bouton.isNull()) {
                Composants::habiller_bouton(suivi.bouton.data(), suivi.variante, suivi.icone);
            }
        }
    }
};

Rabatteur *rabatteur()
{
    static Rabatteur unique;
    static bool branche = false;
    if (!branche) {
        QObject::connect(Theme::notificateur(), &NotificateurTheme::theme_change,
                         &unique, &Rabatteur::rafraichir);
        branche = true;
    }
    return &unique;
}

void suivre(QPushButton *bouton, Composants::Variante variante, Icones::Nom icone)
{
    rabatteur();

    for (BoutonSuivi &suivi : boutons_suivis()) {
        if (suivi.bouton.data() == bouton) {
            suivi.variante = variante;
            suivi.icone = icone;
            return;
        }
    }

    // Nettoyage : les boutons detruits ne doivent pas s'accumuler indefiniment.
    if (boutons_suivis().size() > 64) {
        QVector<BoutonSuivi> vivants;
        for (const BoutonSuivi &suivi : boutons_suivis()) {
            if (!suivi.bouton.isNull()) {
                vivants.append(suivi);
            }
        }
        boutons_suivis() = vivants;
    }

    boutons_suivis().append(BoutonSuivi{bouton, variante, icone});
}
} // namespace

void Composants::habiller_bouton(QPushButton *bouton, Variante variante, Icones::Nom icone)
{
    if (bouton == nullptr) {
        return;
    }

    // La feuille vient de Theme (les couleurs restent la-bas) ; la variante dit
    // seulement laquelle des trois choisir.
    switch (variante) {
    case Variante::Principal:
        Theme::appliquer_variante(bouton, QStringLiteral("boutonPrincipal"));
        break;
    case Variante::Danger:
        Theme::appliquer_variante(bouton, QStringLiteral("boutonDanger"));
        break;
    case Variante::Secondaire:
        Theme::appliquer_variante(bouton, QStringLiteral("boutonSecondaire"));
        break;
    }

    bouton->setCursor(Qt::PointingHandCursor);
    bouton->setMinimumHeight(Jetons::Espace::xxl + Jetons::Espace::xs);   // 36 px

    if (icone != Icones::Nom::Aucune) {
        // La couleur de l'icone suit la variante : blanche sur un fond plein,
        // celle du texte sur un fond clair.
        const QColor normale = (variante == Variante::Secondaire)
                                   ? QColor(Theme::textePrincipal())
                                   : QColor(Theme::texteSurFondPlein());
        // Defaut corrige par le sprint 02 : un bouton desactive gardait l'icone
        // normale -- blanche sur le fond clair du bouton desactive, donc invisible.
        // Un bouton desactive se lit : son icone prend le gris du texte secondaire
        // (5,97:1 sur le fond de l'application, au-dessus du seuil de 3:1).
        const QColor desactivee = QColor(Theme::texteSecondaire());
        bouton->setIcon(Icones::icone_bouton(icone, Jetons::Icone::petite, normale, desactivee));
        bouton->setIconSize(QSize(Jetons::Icone::petite, Jetons::Icone::petite));
    }

    // Retenu pour pouvoir refaire l'icone quand le theme change.
    suivre(bouton, variante, icone);
}

QFrame *Composants::carte(QWidget *parent)
{
    auto *carte = new QFrame(parent);
    carte->setObjectName(QStringLiteral("carte"));
    return carte;
}

QPushButton *Composants::bouton_navigation(const QString &texte, Icones::Nom icone, QWidget *parent)
{
    auto *bouton = new QPushButton(texte, parent);
    bouton->setObjectName(QStringLiteral("boutonNavigation"));
    bouton->setCheckable(true);
    bouton->setCursor(Qt::PointingHandCursor);
    // Le focus clavier doit etre possible partout (critere 6) : un bouton de
    // navigation est un bouton comme un autre.
    bouton->setFocusPolicy(Qt::StrongFocus);
    bouton->setIcon(Icones::deux_etats(icone, Jetons::Icone::grande,
                                       QColor(Theme::texteSurLaterale()),
                                       QColor(Theme::texteSurFondPlein())));
    bouton->setIconSize(QSize(Jetons::Icone::grande, Jetons::Icone::grande));
    return bouton;
}

QTableWidget *Composants::tableau(const QStringList &entetes, QWidget *parent)
{
    auto *tableau = new QTableWidget(0, entetes.size(), parent);
    tableau->setHorizontalHeaderLabels(entetes);

    // Le tableau du produit : pas de grille, une ligne sur deux teintee, selection par
    // ligne entiere, aucune case modifiable a la main.
    tableau->setShowGrid(false);
    tableau->setAlternatingRowColors(true);
    tableau->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableau->setSelectionMode(QAbstractItemView::SingleSelection);
    tableau->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableau->setWordWrap(false);
    tableau->verticalHeader()->setVisible(false);
    tableau->verticalHeader()->setDefaultSectionSize(Jetons::Espace::xxl +
                                                     Jetons::Espace::l); // 48 px
    tableau->horizontalHeader()->setHighlightSections(false);
    tableau->horizontalHeader()->setSectionsClickable(false);
    tableau->setFrameShape(QFrame::NoFrame);
    tableau->setFocusPolicy(Qt::StrongFocus);
    return tableau;
}

QTableWidgetItem *Composants::cellule(const QString &texte, Qt::Alignment alignement)
{
    auto *element = new QTableWidgetItem(texte);
    element->setTextAlignment(alignement);
    element->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    return element;
}

QTableWidgetItem *Composants::cellule_montant(const QString &texte, bool negatif)
{
    // Chiffres tabulaires (lot U-6) : c'est ici, et pas dans chaque page, que les montants
    // prennent la police qui aligne les colonnes verticalement.
    auto *element = cellule(texte, Qt::AlignRight | Qt::AlignVCenter);
    // La couleur vient du theme, jamais d'une valeur ecrite ici (critere 1 de M8-U).
    element->setForeground(QColor(negatif ? Theme::negatif() : Theme::positif()));
    QFont police = Composants::police_montants();
    police.setWeight(QFont::DemiBold);
    element->setFont(police);
    return element;
}

bool Composants::confirmer(QWidget *parent, const QString &titre, const QString &texte,
                           const QString &verbe, bool danger)
{
    QMessageBox boite(parent);
    boite.setWindowTitle(titre);
    boite.setText(texte);
    boite.setIcon(danger ? QMessageBox::Warning : QMessageBox::Question);

    QPushButton *valider = boite.addButton(verbe,
                                           danger ? QMessageBox::DestructiveRole
                                                  : QMessageBox::AcceptRole);
    QPushButton *annuler = boite.addButton(QObject::tr("Annuler"), QMessageBox::RejectRole);
    habiller_bouton(valider, danger ? Variante::Danger : Variante::Principal);
    habiller_bouton(annuler, Variante::Secondaire);
    // Le bouton sur se choisit par defaut : une touche Entree par megarde ne detruit rien.
    boite.setDefaultButton(annuler);
    boite.exec();
    return boite.clickedButton() == valider;
}

void Composants::informer(QWidget *parent, const QString &titre, const QString &texte)
{
    QMessageBox boite(parent);
    boite.setWindowTitle(titre);
    boite.setText(texte);
    boite.setIcon(QMessageBox::Information);
    QPushButton *compris = boite.addButton(QObject::tr("Compris"), QMessageBox::AcceptRole);
    habiller_bouton(compris, Variante::Principal);
    boite.setDefaultButton(compris);
    boite.exec();
}

QTableView *Composants::vue_tableau(QWidget *parent)
{
    auto *vue = new QTableView(parent);
    vue->setShowGrid(false);
    vue->setAlternatingRowColors(true);
    vue->setSelectionBehavior(QAbstractItemView::SelectRows);
    vue->setSelectionMode(QAbstractItemView::SingleSelection);
    vue->setEditTriggers(QAbstractItemView::NoEditTriggers);
    vue->setWordWrap(false);
    vue->verticalHeader()->setVisible(false);
    vue->verticalHeader()->setDefaultSectionSize(Jetons::Espace::xxl + Jetons::Espace::l); // 48 px
    vue->horizontalHeader()->setHighlightSections(false);
    // Les en-tetes sont cliquables : c'est le tri de la fiche M4 (R7).
    vue->horizontalHeader()->setSectionsClickable(true);
    vue->horizontalHeader()->setSortIndicatorShown(true);
    vue->setFrameShape(QFrame::NoFrame);
    vue->setFocusPolicy(Qt::StrongFocus);
    // Tri par la valeur (Qt::UserRole) : c'est le proxy qui la declare, la vue s'y range.
    vue->setSortingEnabled(false);
    return vue;
}

// ------------------------------------------------------------------------------------------
// Police des montants (lot U-6). Mesure, pas espoir : on compare l'avance des dix chiffres.
// ------------------------------------------------------------------------------------------
namespace
{
// Les familles essayees, dans l'ordre. Toutes sont presentes sur Windows (kit du professeur)
// ou sur une installation Linux standard ; aucune dependance n'est ajoutee au projet.
const char *const FAMILLES_A_CHIFFRES_TABULAIRES[] = {
    "Segoe UI", "DejaVu Sans", "Liberation Sans", "Verdana", "Tahoma", "Noto Sans"
};
}

bool Composants::chiffres_tabulaires(const QFont &police)
{
    const QFontMetricsF mesures(police);
    const qreal reference = mesures.horizontalAdvance(QLatin1Char('0'));
    for (char chiffre = '1'; chiffre <= '9'; ++chiffre) {
        if (!qFuzzyCompare(mesures.horizontalAdvance(QLatin1Char(chiffre)), reference)) {
            return false;
        }
    }
    return true;
}

QFont Composants::police_montants(const QFont &depart, const QStringList &familles,
                                 const std::function<bool(const QFont &)> &mesure)
{
    // 1. La police de depart convient-elle deja ? C'est le cas le plus frequent : on ne change
    //    alors RIEN a l'apparence, on le constate.
    if (mesure(depart)) {
        return depart;
    }

    // 2. Sinon, on essaie les familles installees, en gardant le corps et la graisse du depart.
    //    Une famille absente de la machine est sautee, pas inventee.
    const QStringList disponibles = QFontDatabase().families();
    for (const QString &nom : familles) {
        if (!disponibles.contains(nom, Qt::CaseInsensitive)) {
            continue;
        }
        QFont candidate = depart;
        candidate.setFamily(nom);
        if (mesure(candidate)) {
            return candidate;
        }
    }

    // 3. Aucune : on renvoie la police de depart plutot qu'une police au hasard.
    return depart;
}

QFont Composants::police_montants()
{
    QStringList familles;
    const int nombre = int(sizeof(FAMILLES_A_CHIFFRES_TABULAIRES)
                           / sizeof(FAMILLES_A_CHIFFRES_TABULAIRES[0]));
    for (int i = 0; i < nombre; ++i) {
        familles << QString::fromLatin1(FAMILLES_A_CHIFFRES_TABULAIRES[i]);
    }

    return police_montants(QApplication::font(), familles,
                           [](const QFont &police) { return chiffres_tabulaires(police); });
}

namespace
{
// Le filtre qui rend une liste desélectionnable. Il vit dans cet unité de compilation : aucune
// API publique n'est ajoutee, seul `Composants::permettre_deselection` sort.
class DeselecteurDeListe : public QObject
{
public:
    explicit DeselecteurDeListe(QAbstractItemView *vue)
        : QObject(vue)
        , m_vue(vue)
    {
    }

protected:
    bool eventFilter(QObject *objet, QEvent *evenement) override
    {
        QAbstractItemView *vue = m_vue.data();
        if (vue == nullptr) {
            return false;
        }
        QItemSelectionModel *selection = vue->selectionModel();
        if (selection == nullptr) {
            return false;
        }

        if (evenement->type() == QEvent::MouseButtonPress && objet == vue->viewport()) {
            auto *clic = static_cast<QMouseEvent *>(evenement);
            if (clic->button() == Qt::LeftButton && !vue->indexAt(clic->pos()).isValid()) {
                // `clear` efface la selection ET l'index courant : sans l'index courant, la
                // ligne resterait « courante » et les pages relisent souvent les deux.
                selection->clear();
            }
            // L'evenement continue : le clic garde son role (focus au clavier, fermeture
            // d'un editeur en cours). On ne l'avale pas.
            return false;
        }

        // Le focus est en general sur le VIEWPORT, pas sur la vue elle-meme : mesurer sur la
        // page Categories l'a montre (Echap sans effet tant que seul `vue` etait ecoute).
        if (evenement->type() == QEvent::KeyPress && (objet == vue || objet == vue->viewport())) {
            auto *touche = static_cast<QKeyEvent *>(evenement);
            if (touche->key() == Qt::Key_Escape && selection->hasSelection()) {
                selection->clear();
                // Echap n'est avale QUE s'il y avait quelque chose a annuler : sinon une
                // boite de dialogue ouverte par-dessus continue de se fermer normalement.
                return true;
            }
        }

        return false;
    }

private:
    QPointer<QAbstractItemView> m_vue;
};
} // namespace

bool Composants::permettre_deselection(QAbstractItemView *vue)
{
    if (vue == nullptr || vue->selectionModel() == nullptr) {
        return false;
    }
    // Une propriete dynamique, et PAS findChild : la classe du filtre n'a pas Q_OBJECT (elle
    // ne declare ni signal ni slot), donc qobject_cast la confond avec n'importe quel enfant
    // et le premier `findChild` renverrait vrai avant meme d'avoir installe quoi que ce soit
    // (defaut mesure le 10/12 : les six cas de desélection echouaient pour cette raison).
    static const char CLE[] = "cashflood_liste_deselectionnable";
    if (vue->property(CLE).toBool()) {
        return true; // deja installe
    }

    auto *deselecteur = new DeselecteurDeListe(vue);
    vue->viewport()->installEventFilter(deselecteur);
    vue->installEventFilter(deselecteur);
    vue->setProperty(CLE, true);
    return true;
}

int Composants::declarer_ordre_tabulation(QWidget *conteneur)
{
    if (conteneur == nullptr) {
        return 0;
    }

    // On ne chaine que ce que l'utilisateur peut atteindre : visible, actif, et arretable au Tab.
    // Le QLineEdit interne d'un compteur ou d'une liste deroulante n'est pas un element d'ecran :
    // c'est le relais de son parent, on garde le parent.
    QList<QWidget *> elements;
    const QList<QWidget *> candidats = conteneur->findChildren<QWidget *>();
    for (QWidget *candidat : candidats) {
        if (!candidat->isVisibleTo(conteneur) || !candidat->isEnabled()) {
            continue;
        }
        if (!(candidat->focusPolicy() & Qt::TabFocus)) {
            continue;
        }
        if (qobject_cast<QAbstractSpinBox *>(candidat->parentWidget()) != nullptr
            || qobject_cast<QComboBox *>(candidat->parentWidget()) != nullptr)
            continue;
        elements << candidat;
    }
    if (elements.size() < 2) {
        return elements.size();
    }

    // Ordre visuel : on trie d'abord par ordonnee, puis on regroupe en lignes (8 px de tolerance)
    // et on trie chaque ligne par abscisse. Deux tris a comparateur STRICT : une tolerance dans un
    // comparateur n'est pas un ordre strict, std::sort peut alors boucler (mesure du 05/12).
    const auto y_de = [conteneur](QWidget *widget) {
        return widget->mapTo(conteneur, QPoint(0, 0)).y();
    };
    const auto x_de = [conteneur](QWidget *widget) {
        return widget->mapTo(conteneur, QPoint(0, 0)).x();
    };
    QList<QWidget *> par_ordonnee = elements;
    std::sort(par_ordonnee.begin(), par_ordonnee.end(), [&](QWidget *gauche, QWidget *droite) {
        if (y_de(gauche) != y_de(droite)) {
            return y_de(gauche) < y_de(droite);
        }
        return x_de(gauche) < x_de(droite);
    });

    QHash<QWidget *, int> ligne;
    int numero = -1;
    int ordonnee_precedente = std::numeric_limits<int>::min();
    for (QWidget *widget : par_ordonnee) {
        if (ordonnee_precedente == std::numeric_limits<int>::min()
            || y_de(widget) - ordonnee_precedente > 8)
            ++numero;
        ligne.insert(widget, numero);
        ordonnee_precedente = y_de(widget);
    }

    QList<QWidget *> ordonnes = par_ordonnee;
    std::sort(ordonnes.begin(), ordonnes.end(), [&](QWidget *gauche, QWidget *droite) {
        if (ligne.value(gauche) != ligne.value(droite)) {
            return ligne.value(gauche) < ligne.value(droite);
        }
        return x_de(gauche) < x_de(droite);
    });

    for (int i = 1; i < ordonnes.size(); ++i) {
        QWidget::setTabOrder(ordonnes.at(i - 1), ordonnes.at(i));
    }

    return ordonnes.size();
}

#include "composants.moc"
