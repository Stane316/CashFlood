// ----------------------------------------------------------------------------
// dialogue_etiquette.cpp
// Role : implementation de dialogue_etiquette.h.
// Module : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_etiquette.h"

#include <QButtonGroup>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/modele/palette_categories.h"
#include "core/services/service_etiquette.h"
#include "ui/delegues/delegue_etiquettes.h"
#include "ui/composants.h"
#include "ui/jetons.h"
#include "ui/theme.h"

namespace {
// Largeur du champ du nom : la meme que les autres dialogues de saisie du produit.
const int LARGEUR_CHAMP = 260;
// Cote d'une pastille de couleur : 24 px, comme le selecteur des categories (CO-11).
const int COTE_PASTILLE = 24;
// Nombre de pastilles par ligne : douze teintes + « aucune » = treize, donc 7 puis 6.
const int COLONNES_PASTILLES = 7;
}  // namespace

DialogueEtiquette::DialogueEtiquette(ServiceEtiquette *service, const Etiquette &existante,
                                     QWidget *parent)
    : QDialog(parent)
    , m_service(service)
    , m_existante(existante)
{
    setWindowTitle(existante.id == 0 ? tr("Nouvelle étiquette") : tr("Modifier l'étiquette"));
    construire();
}

int DialogueEtiquette::nombre_choix_couleur() const
{
    // Les douze teintes de la palette etendue, plus « aucune ».
    return PaletteCategories::couleurs_etendues().size() + 1;
}

QString DialogueEtiquette::couleur_choisie() const
{
    if (m_boutons_couleur == nullptr) {
        return QString();
    }
    const int choisi = m_boutons_couleur->checkedId();
    const QStringList douze = PaletteCategories::couleurs_etendues();
    // Index 0 = « aucune » : c'est le service qui attribuera la premiere teinte libre (CO-6),
    // pas le dialogue. -1 (rien de coche) se comporte comme « aucune ».
    if (choisi <= 0 || choisi > douze.size()) {
        return QString();
    }
    return douze.at(choisi - 1);
}

void DialogueEtiquette::construire()
{
    auto *colonne = new QVBoxLayout(this);
    colonne->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                                Jetons::Espace::l);
    colonne->setSpacing(Jetons::Espace::s);

    // --- Le nom -----------------------------------------------------------
    auto *etiquette_nom = new QLabel(tr("Nom de l'étiquette"), this);
    colonne->addWidget(etiquette_nom);

    m_champ_nom = new QLineEdit(m_existante.nom, this);
    m_champ_nom->setObjectName(QStringLiteral("champ_nom_etiquette"));
    m_champ_nom->setMaxLength(ServiceEtiquette::LONGUEUR_NOM_MAX);
    m_champ_nom->setMinimumWidth(LARGEUR_CHAMP);
    // Le texte d'aide est le SEUL endroit ou l'on explique la difference avec une categorie
    // cote saisie (regle 4 du Tech Lead, 11/12/2026) : une phrase, une fois.
    m_champ_nom->setPlaceholderText(tr("Maison, Remboursable, Projet…"));
    colonne->addWidget(m_champ_nom);

    // --- L'apercu : la puce telle qu'elle apparaitra dans le tableau ------
    auto *etiquette_apercu = new QLabel(tr("Aperçu dans la liste des opérations"), this);
    Theme::appliquer_variante(etiquette_apercu, QStringLiteral("etiquetteSecondaire"));
    colonne->addWidget(etiquette_apercu);
    m_apercu = new QLabel(this);
    m_apercu->setObjectName(QStringLiteral("apercu_etiquette"));
    colonne->addWidget(m_apercu);

    // --- Les treize choix de couleur --------------------------------------
    auto *etiquette_couleur = new QLabel(tr("Couleur"), this);
    colonne->addWidget(etiquette_couleur);

    auto *grille = new QGridLayout();
    grille->setSpacing(Jetons::Espace::xs);
    m_boutons_couleur = new QButtonGroup(this);
    m_boutons_couleur->setExclusive(true);

    const QStringList douze = PaletteCategories::couleurs_etendues();

    // Choix 0 : « aucune ». Il n'impose rien et laisse le service attribuer une teinte libre.
    auto *aucune = new QToolButton(this);
    aucune->setObjectName(QStringLiteral("boutonCouleur0"));
    aucune->setCheckable(true);
    aucune->setText(tr("auto"));
    aucune->setToolTip(tr("Laisser l'application choisir une couleur libre"));
    aucune->setFixedSize(COTE_PASTILLE * 2, COTE_PASTILLE);
    m_boutons_couleur->addButton(aucune, 0);
    grille->addWidget(aucune, 0, 0);

    int index_courant = 0;
    for (int i = 0; i < douze.size(); ++i) {
        const QString couleur = douze.at(i);
        auto *bouton = new QToolButton(this);
        bouton->setObjectName(QStringLiteral("boutonCouleur%1").arg(i + 1));
        bouton->setCheckable(true);
        bouton->setToolTip(couleur);
        bouton->setAccessibleName(tr("Couleur %1").arg(couleur));
        bouton->setFixedSize(COTE_PASTILLE, COTE_PASTILLE);
        // La pastille est peinte par le composant commun, exactement comme dans le tableau
        // des categories : une seule definition du rond de couleur dans tout le produit.
        bouton->setIcon(QIcon(Composants::pastille_categorie(couleur, COTE_PASTILLE - 6)));
        bouton->setIconSize(QSize(COTE_PASTILLE - 6, COTE_PASTILLE - 6));
        m_boutons_couleur->addButton(bouton, i + 1);
        grille->addWidget(bouton, (i + 1) / COLONNES_PASTILLES, (i + 1) % COLONNES_PASTILLES);

        const bool est_la_couleur_courante =
            !m_existante.couleur.isEmpty()
            && m_existante.couleur.compare(couleur, Qt::CaseInsensitive) == 0;
        if (est_la_couleur_courante) {
            index_courant = i + 1;
        }
    }
    colonne->addLayout(grille);

    m_erreur = new QLabel(this);
    m_erreur->setObjectName(QStringLiteral("erreur_etiquette"));
    m_erreur->setWordWrap(true);
    m_erreur->setVisible(false);
    Theme::appliquer_variante(m_erreur, QStringLiteral("etiquetteErreur"));
    colonne->addWidget(m_erreur);

    // --- Les boutons ------------------------------------------------------
    auto *boutons = new QDialogButtonBox(this);
    auto *valider = boutons->addButton(m_existante.id == 0 ? tr("Créer") : tr("Enregistrer"),
                                       QDialogButtonBox::AcceptRole);
    auto *annuler = boutons->addButton(tr("Annuler"), QDialogButtonBox::RejectRole);
    Composants::habiller_bouton(valider, Composants::Variante::Principal);
    Composants::habiller_bouton(annuler, Composants::Variante::Secondaire);
    colonne->addWidget(boutons);

    connect(valider, &QPushButton::clicked, this, &DialogueEtiquette::accept);
    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_boutons_couleur, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &DialogueEtiquette::choisir_couleur);
    // Le nom change l'apercu au fil de la frappe : on voit ce qu'on ecrit avant de valider.
    connect(m_champ_nom, &QLineEdit::textChanged, this,
            [this](const QString &) { choisir_couleur(m_boutons_couleur->checkedId()); });

    m_boutons_couleur->button(index_courant)->setChecked(true);
    choisir_couleur(index_courant);

    m_champ_nom->setFocus();
    m_champ_nom->selectAll();
}

void DialogueEtiquette::choisir_couleur(int index)
{
    Q_UNUSED(index)
    if (m_apercu == nullptr) {
        return;
    }

    // L'apercu est la PUCE REELLE (meme delegue, meme dessin) : ce que l'utilisateur voit ici
    // est exactement ce qu'il verra dans le tableau des operations.
    const QString nom = m_champ_nom->text().trimmed().isEmpty() ? tr("nom")
                                                                : m_champ_nom->text().trimmed();
    QString couleur = couleur_choisie();
    if (couleur.isEmpty()) {
        // « auto » : on montre la teinte que le service attribuerait, sans l'ecrire.
        couleur = PaletteCategories::premiere_libre(QStringList());
    }
    m_apercu->setPixmap(DelegueEtiquettes::puce(couleur, nom, Theme::fondSurface()));
}

void DialogueEtiquette::montrer_erreur(const QString &message)
{
    m_erreur->setText(message);
    m_erreur->setVisible(!message.isEmpty());
}

void DialogueEtiquette::accept()
{
    montrer_erreur(QString());
    if (m_service == nullptr) {
        reject();
        return;
    }

    const QString nom = m_champ_nom->text();
    const QString couleur = couleur_choisie();

    const Resultat resultat = (m_existante.id == 0) ? m_service->creer(nom, couleur)
                                                    : m_service->renommer(m_existante.id, nom,
                                                                         couleur);
    if (!resultat.est_succes()) {
        // La fenetre reste OUVERTE : l'utilisateur corrige, il ne recommence pas.
        montrer_erreur(resultat.message());
        return;
    }

    m_nom_enregistre = nom.trimmed();
    QDialog::accept();
}
