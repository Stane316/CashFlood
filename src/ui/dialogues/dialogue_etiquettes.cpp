// ----------------------------------------------------------------------------
// dialogue_etiquettes.cpp
// Role : implementation de dialogue_etiquettes.h.
// Module : BO-3 (sprint 08)   Auteur : Stane   Date : 13/12/2026
// ----------------------------------------------------------------------------
#include "dialogue_etiquettes.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/modele/palette_categories.h"
#include "core/services/service_etiquette.h"
#include "ui/composants.h"
#include "ui/delegues/delegue_etiquettes.h"
#include "ui/dialogues/dialogue_etiquette.h"
#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/retours.h"
#include "ui/theme.h"

namespace {
const int LARGEUR_FENETRE = 420;
const int HAUTEUR_LISTE = 240;
}  // namespace

DialogueEtiquettes::DialogueEtiquettes(ServiceEtiquette *service, QWidget *parent)
    : QDialog(parent)
    , m_service(service)
{
    setWindowTitle(tr("Étiquettes"));

    auto *colonne = new QVBoxLayout(this);
    colonne->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                                Jetons::Espace::l);
    colonne->setSpacing(Jetons::Espace::s);

    auto *titre = new QLabel(tr("Étiquettes libres"), this);
    Theme::appliquer_variante(titre, QStringLiteral("etiquetteTitre"));
    colonne->addWidget(titre);

    // Regle 4 du Tech Lead (11/12/2026) : le texte d'aide qui distingue categorie et
    // etiquette, ecrit UNE fois, ici. C'est le seul endroit ou l'utilisateur apprend la
    // difference avant de s'en servir.
    auto *aide = new QLabel(
        tr("Une catégorie range l'opération et porte le budget. Une étiquette la décrit "
           "autrement : pour qui, où, remboursable. Une opération peut porter plusieurs "
           "étiquettes."),
        this);
    aide->setObjectName(QStringLiteral("aide_etiquettes"));
    aide->setWordWrap(true);
    Theme::appliquer_variante(aide, QStringLiteral("etiquetteSecondaire"));
    colonne->addWidget(aide);

    m_resume = new QLabel(this);
    m_resume->setObjectName(QStringLiteral("resume_etiquettes"));
    Theme::appliquer_variante(m_resume, QStringLiteral("etiquetteSecondaire"));
    colonne->addWidget(m_resume);

    m_liste = new QListWidget(this);
    m_liste->setObjectName(QStringLiteral("liste_etiquettes"));
    m_liste->setMinimumHeight(HAUTEUR_LISTE);
    // Le nom d'une etiquette peut etre long : la liste defile horizontalement plutot que de
    // rogner le texte (meme regle que la colonne du tableau).
    m_liste->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_liste->setTextElideMode(Qt::ElideNone);
    m_liste->setAlternatingRowColors(true);
    m_liste->setSelectionMode(QAbstractItemView::SingleSelection);
    // Sans cette ligne, Tab reste dans la liste et les boutons ne sont jamais atteignables
    // au clavier (meme correctif que la page Categories, 05/12).
    m_liste->setTabKeyNavigation(false);
    colonne->addWidget(m_liste, 1);

    // Etat vide honnete : la phrase exacte demandee par la fiche (§7).
    m_vide = new QLabel(
        tr("Aucune étiquette. Créez-en une pour classer vos transactions autrement que par "
           "catégorie."),
        this);
    m_vide->setObjectName(QStringLiteral("etat_vide_etiquettes"));
    m_vide->setWordWrap(true);
    Theme::appliquer_variante(m_vide, QStringLiteral("etiquetteSecondaire"));
    colonne->addWidget(m_vide);

    auto *actions = new QHBoxLayout();
    actions->setSpacing(Jetons::Espace::s);
    auto *bouton_creer = new QPushButton(tr("Nouvelle étiquette"), this);
    bouton_creer->setObjectName(QStringLiteral("bouton_creer_etiquette"));
    Composants::habiller_bouton(bouton_creer, Composants::Variante::Principal,
                                Icones::Nom::Ajouter);
    m_bouton_renommer = new QPushButton(tr("Renommer"), this);
    m_bouton_renommer->setObjectName(QStringLiteral("bouton_renommer_etiquette"));
    Composants::habiller_bouton(m_bouton_renommer, Composants::Variante::Secondaire,
                                Icones::Nom::Modifier);
    m_bouton_supprimer = new QPushButton(tr("Supprimer"), this);
    m_bouton_supprimer->setObjectName(QStringLiteral("bouton_supprimer_etiquette"));
    Composants::habiller_bouton(m_bouton_supprimer, Composants::Variante::Danger,
                                Icones::Nom::Supprimer);
    auto *fermer = new QPushButton(tr("Fermer"), this);

    actions->addWidget(bouton_creer);
    actions->addWidget(m_bouton_renommer);
    actions->addWidget(m_bouton_supprimer);
    actions->addStretch(1);
    actions->addWidget(fermer);
    colonne->addLayout(actions);

    // Aucun texte rogne : la largeur minimale est celle que reclame la rangee de boutons,
    // pas un nombre choisi a l'oeil. Mesure du 13/12/2026 : a 420 px, « Nouvelle etiquette »
    // et « Supprimer » sortaient coupes de la fenetre.
    const int largeur_boutons = actions->minimumSize().width();
    setMinimumWidth(qMax(LARGEUR_FENETRE,
                         largeur_boutons + Jetons::Espace::l * 2 + Jetons::Espace::s * 4));

    connect(bouton_creer, &QPushButton::clicked, this, &DialogueEtiquettes::creer);
    connect(m_bouton_renommer, &QPushButton::clicked, this,
            &DialogueEtiquettes::renommer_selection);
    connect(m_bouton_supprimer, &QPushButton::clicked, this,
            &DialogueEtiquettes::supprimer_selection);
    connect(fermer, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_liste, &QListWidget::itemSelectionChanged, this,
            &DialogueEtiquettes::mise_a_jour_boutons);
    connect(m_liste, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *) { renommer_selection(); });

    if (m_service != nullptr) {
        connect(m_service, &ServiceEtiquette::etiquettes_modifiees, this,
                &DialogueEtiquettes::rafraichir);
    }

    rafraichir();
}

int DialogueEtiquettes::nombre_affiche() const
{
    return m_liste != nullptr ? m_liste->count() : 0;
}

void DialogueEtiquettes::rafraichir()
{
    m_liste->clear();
    if (m_service == nullptr) {
        return;
    }

    const QList<Etiquette> etiquettes = m_service->lister_avec_nombres();
    for (const Etiquette &etiquette : etiquettes) {
        // La puce du tableau, telle quelle : la gestion montre ce que l'utilisateur verra.
        auto *ligne = new QListWidgetItem(
            QIcon(DelegueEtiquettes::marque(etiquette.couleur, Theme::fondSurface())),
            // Regle 2 : l'etiquette s'ecrit avec son diese, et le nombre d'usages est dit
            // ici -- c'est ce que la confirmation de suppression annoncera.
            QStringLiteral("%1   ·   %2")
                .arg(DelegueEtiquettes::libelle(etiquette.nom))
                .arg(etiquette.utilisations == 0
                         ? tr("aucune opération")
                         : (etiquette.utilisations == 1
                                ? tr("1 opération")
                                : tr("%1 opérations").arg(etiquette.utilisations))));
        ligne->setData(Qt::UserRole, etiquette.id);
        ligne->setToolTip(etiquette.utilisations == 0
                              ? tr("Cette étiquette n'est utilisée par aucune opération.")
                              : tr("%1 opération(s) portent cette étiquette ; elles seront "
                                   "conservées si vous supprimez l'étiquette.")
                                    .arg(etiquette.utilisations));
        m_liste->addItem(ligne);
    }

    m_resume->setText(etiquettes.isEmpty()
                          ? tr("Aucune étiquette.")
                          : tr("%1 étiquette(s)").arg(etiquettes.size()));
    // L'etat vide ne remplace pas la liste : il la complete. Une liste vide ET une phrase
    // disent la meme chose, et le bouton « Nouvelle etiquette » reste visible dans les deux
    // cas -- c'est par lui qu'on sort de l'etat vide.
    m_vide->setVisible(etiquettes.isEmpty());
    mise_a_jour_boutons();
}

int DialogueEtiquettes::identifiant_selectionne() const
{
    const QListWidgetItem *ligne = m_liste->currentItem();
    return ligne != nullptr ? ligne->data(Qt::UserRole).toInt() : 0;
}

void DialogueEtiquettes::mise_a_jour_boutons()
{
    const bool quelque_chose = identifiant_selectionne() != 0;
    m_bouton_renommer->setEnabled(quelque_chose);
    m_bouton_supprimer->setEnabled(quelque_chose);
}

void DialogueEtiquettes::creer()
{
    if (m_service == nullptr) {
        return;
    }
    DialogueEtiquette dialogue(m_service, Etiquette(), this);
    if (dialogue.exec() == QDialog::Accepted) {
        rafraichir();
    }
}

void DialogueEtiquettes::renommer_selection()
{
    const int id = identifiant_selectionne();
    if (id == 0 || m_service == nullptr) {
        return;
    }
    DialogueEtiquette dialogue(m_service, m_service->trouver(id), this);
    if (dialogue.exec() == QDialog::Accepted) {
        rafraichir();
    }
}

void DialogueEtiquettes::supprimer_selection()
{
    const int id = identifiant_selectionne();
    if (id == 0 || m_service == nullptr) {
        return;
    }

    const Etiquette etiquette = m_service->trouver(id);
    const int usages = m_service->nombre_transactions(id);

    // « L'utilisateur est prevenu du nombre d'utilisations, confirme ; les liaisons
    // disparaissent, les transactions restent » (fiche §7). La phrase le dit mot pour mot.
    const QString texte =
        usages == 0
            ? tr("Supprimer l'étiquette « %1 » ?\n\nAucune opération ne la porte.")
                  .arg(DelegueEtiquettes::libelle(etiquette.nom))
            : tr("Supprimer l'étiquette « %1 » ?\n\n%2 opération(s) la portent : elles seront "
                 "conservées, mais elles perdront cette étiquette.")
                  .arg(DelegueEtiquettes::libelle(etiquette.nom))
                  .arg(usages);

    if (!Composants::confirmer(this, tr("Supprimer l'étiquette"), texte, tr("Supprimer"), true)) {
        return;
    }

    const Resultat resultat = m_service->supprimer(id);
    if (!resultat.est_succes()) {
        Composants::informer(this, tr("Suppression impossible"), resultat.message());
        return;
    }
    rafraichir();
}
