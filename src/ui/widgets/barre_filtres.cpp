// ----------------------------------------------------------------------------
// barre_filtres.cpp
// Role : implementation de barre_filtres.h.
// Module : M6 (recherche et filtres)   Auteur : Stane   Date : 03/12/2026 (lot L7)
// ----------------------------------------------------------------------------
#include "barre_filtres.h"

#include "ui/champs/champ_montant.h"
#include "ui_barre_filtres.h"

#include <QCheckBox>
#include <QComboBox>
#include <QIcon>
#include <QDate>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/formatage_montant.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_etiquette.h"
#include "ui/composants.h"
#include "ui/delegues/delegue_etiquettes.h"
#include "ui/delegues/delegue_pastille.h"
#include "ui/theme.h"

namespace {
// Pause, en millisecondes, apres la derniere lettre tapee avant de lancer la recherche :
// assez courte pour paraitre immediate, assez longue pour ne pas relancer a chaque touche.
// Nommee (RT-15) : jamais 300 en clair dans le code.
const int DELAI_TEXTE_MS = 300;

}  // namespace

BarreFiltres::BarreFiltres(ServiceCompte *comptes, ServiceCategorie *categories,
                           QWidget *parent, ServiceEtiquette *etiquettes)
    : QWidget(parent)
    , m_ui(new Ui::BarreFiltres)
    , m_comptes(comptes)
    , m_categories(categories)
    , m_etiquettes(etiquettes)
    , m_erreur_de_saisie(false)
{
    m_ui->setupUi(this);

    // S8b : la barre vit DANS la page, qui a deja ses marges. Les 9 px par defaut de Qt
    // faisaient 18 px de marge doublee, pris sur la hauteur du tableau (mesure du 07/12 :
    // la barre occupait 141 px, dont 18 de marge inutile).
    m_ui->verticalLayout->setContentsMargins(0, 0, 0, 0);

    Composants::habiller_bouton(m_ui->bouton_reinitialiser, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_ce_mois, Composants::Variante::Secondaire);
    Composants::habiller_bouton(m_ui->bouton_mois_dernier, Composants::Variante::Secondaire);
    Theme::appliquer_variante(m_ui->etiquette_erreur, QStringLiteral("etiquetteErreur"));
    afficher_erreur(QString());

    // C14 : les deux bornes de montant n'acceptent que des chiffres, et le disent dans
    // l'etiquette d'erreur de la barre (celle qui sert deja aux bornes incoherentes).
    m_saisie_montant_min = ChampMontant::installer(m_ui->champ_montant_min,
                                                   m_ui->etiquette_erreur, false);
    m_saisie_montant_max = ChampMontant::installer(m_ui->champ_montant_max,
                                                   m_ui->etiquette_erreur, false);

    // BO-3 (CO-9) : la liste des categories porte la pastille de chacune. Le delegue est pose
    // une fois ; les icones sont reposees a chaque remplissage (rafraichir_listes() y repasse).
    m_ui->liste_deroulante_categorie->setItemDelegate(
        new DeleguePastille(m_ui->liste_deroulante_categorie));
    m_ui->liste_deroulante_categorie->setIconSize(
        QSize(DeleguePastille::COTE_PASTILLE, DeleguePastille::COTE_PASTILLE));

    // Sprint 08 : le critere « Etiquette » est cree ICI, au code. Il n'entre pas dans le .ui
    // (critere de sortie du sprint) et il vit sur sa propre ligne de la zone repliee, posee
    // par installer_bouton_filtres().
    {
        auto *ligne = new QWidget(this);
        ligne->setObjectName(QStringLiteral("ligne_etiquette"));
        auto *disposition = new QHBoxLayout(ligne);
        disposition->setContentsMargins(0, 0, 0, 0);
        disposition->setSpacing(8);
        auto *etiquette = new QLabel(tr("Étiquette"), ligne);
        Theme::appliquer_variante(etiquette, QStringLiteral("etiquetteSecondaire"));
        m_liste_etiquettes = new QComboBox(ligne);
        m_liste_etiquettes->setObjectName(QStringLiteral("liste_deroulante_etiquette"));
        m_liste_etiquettes->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_liste_etiquettes->setToolTip(
            tr("N'afficher que les opérations qui portent une étiquette donnée."));
        disposition->addWidget(etiquette);
        disposition->addWidget(m_liste_etiquettes, 1);
        m_ligne_etiquette = ligne;
        connect(m_liste_etiquettes,
                QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &BarreFiltres::sur_critere_modifie);
    }

    remplir_listes();
    activer_dates();

    m_ui->selecteur_date_min->setDate(QDate::currentDate());
    m_ui->selecteur_date_max->setDate(QDate::currentDate());

    // Le texte passe par la minuterie : chaque lettre la relance, seule la derniere compte.
    m_minuterie_texte.setSingleShot(true);
    m_minuterie_texte.setInterval(DELAI_TEXTE_MS);
    connect(&m_minuterie_texte, &QTimer::timeout, this, &BarreFiltres::emettre_filtre);
    connect(m_ui->champ_texte, &QLineEdit::textChanged, this, &BarreFiltres::sur_texte_modifie);

    // Tout le reste s'applique tout de suite : une liste deroulante n'a pas de frappe.
    connect(m_ui->liste_deroulante_compte, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->liste_deroulante_categorie, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->liste_deroulante_type, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->selecteur_date_min, &QDateEdit::dateChanged, this,
            &BarreFiltres::sur_critere_modifie);
    connect(m_ui->selecteur_date_max, &QDateEdit::dateChanged, this,
            &BarreFiltres::sur_critere_modifie);
    connect(m_ui->case_date_min, &QCheckBox::toggled, this, &BarreFiltres::sur_critere_modifie);
    connect(m_ui->case_date_max, &QCheckBox::toggled, this, &BarreFiltres::sur_critere_modifie);

    // Les montants attendent la FIN de la saisie : on n'interprete pas « 1 », puis « 10 »,
    // puis « 100 » a chaque chiffre (fiche M6, U2).
    connect(m_ui->champ_montant_min, &QLineEdit::editingFinished,
            this, &BarreFiltres::emettre_filtre);
    connect(m_ui->champ_montant_max, &QLineEdit::editingFinished,
            this, &BarreFiltres::emettre_filtre);

    connect(m_ui->bouton_reinitialiser, &QPushButton::clicked, this,
            &BarreFiltres::sur_reinitialiser);
    connect(m_ui->bouton_ce_mois, &QPushButton::clicked, this, &BarreFiltres::sur_ce_mois);
    connect(m_ui->bouton_mois_dernier, &QPushButton::clicked, this,
            &BarreFiltres::sur_mois_dernier);

    // A l'ouverture, aucun filtre n'est pose : « Reinitialiser » n'a rien a faire et se
    // montre tel quel. Un bouton grise dit « pas maintenant » ; un bouton actif qui ne fait
    // rien dit « casse » — et c'est ce qu'on nous a signale le 09/12.
    m_ui->bouton_reinitialiser->setEnabled(false);
}

BarreFiltres::~BarreFiltres()
{
    delete m_ui;
}

void BarreFiltres::rafraichir_listes()
{
    // On memorise des IDENTIFIANTS, pas des index : ajouter une categorie decale les index,
    // et l'utilisateur se retrouverait filtre sur autre chose que ce qu'il avait choisi.
    const int compte_id = m_ui->liste_deroulante_compte->currentData().toInt();
    const int categorie_id = m_ui->liste_deroulante_categorie->currentData().toInt();
    const int type = m_ui->liste_deroulante_type->currentData().toInt();
    const int etiquette_id = m_liste_etiquettes != nullptr
                                 ? m_liste_etiquettes->currentData().toInt()
                                 : 0;

    // Vider puis remplir : sans le clear(), chaque rechargement doublerait les entrees.
    // Les signaux sont bloques pour qu'un rechargement n'annonce pas trois filtres.
    {
        const QSignalBlocker bloque_compte(m_ui->liste_deroulante_compte);
        const QSignalBlocker bloque_categorie(m_ui->liste_deroulante_categorie);
        const QSignalBlocker bloque_type(m_ui->liste_deroulante_type);

        m_ui->liste_deroulante_compte->clear();
        m_ui->liste_deroulante_categorie->clear();
        m_ui->liste_deroulante_type->clear();
        const QSignalBlocker bloque_etiquette(m_liste_etiquettes);
        if (m_liste_etiquettes != nullptr) {
            m_liste_etiquettes->clear();
        }
        remplir_listes();

        // Etiquette supprimee (R-17) : la liste retombe sur sa valeur neutre, et le compteur
        // du bouton le dit -- comme pour les categories.
        if (m_liste_etiquettes != nullptr) {
            const int ligne = m_liste_etiquettes->findData(etiquette_id);
            m_liste_etiquettes->setCurrentIndex(ligne >= 0 ? ligne : 0);
        }

        // findData rend -1 quand la ligne a disparu : on retombe alors sur l'entree 0,
        // qui est la valeur neutre (c'est exactement ce que demande R-17).
        const int ligne_compte = m_ui->liste_deroulante_compte->findData(compte_id);
        m_ui->liste_deroulante_compte->setCurrentIndex(ligne_compte >= 0 ? ligne_compte : 0);

        const int ligne_categorie = m_ui->liste_deroulante_categorie->findData(categorie_id);
        m_ui->liste_deroulante_categorie->setCurrentIndex(ligne_categorie >= 0 ? ligne_categorie : 0);

        const int ligne_type = m_ui->liste_deroulante_type->findData(type);
        m_ui->liste_deroulante_type->setCurrentIndex(ligne_type >= 0 ? ligne_type : 0);
    }

    // Une liste qui retombe sur sa valeur neutre (categorie supprimee, R-17) fait tomber
    // un critere : le compteur du bouton doit le dire, meme si personne n'a rien clique.
    mettre_a_jour_bouton_filtres();
}

void BarreFiltres::remplir_listes()
{
    // La premiere entree est la valeur neutre : elle doit exister pour que l'utilisateur
    // puisse revenir a « tous les comptes ». On lit currentData(), jamais le texte.
    m_ui->liste_deroulante_compte->addItem(tr("Tous les comptes"), 0);
    if (m_comptes != nullptr) {
        const QList<Compte> comptes = m_comptes->lister();
        for (const Compte &compte : comptes) {
            m_ui->liste_deroulante_compte->addItem(compte.nom, compte.id);
        }
    }

    m_ui->liste_deroulante_categorie->addItem(tr("Toutes les catégories"), 0);
    if (m_categories != nullptr) {
        const QList<Categorie> categories = m_categories->lister();
        for (const Categorie &categorie : categories) {
            // L'icone passe par addItem : elle sert dans la liste ouverte (delegue) ET dans la
            // case fermee de la liste deroulante, sans deuxieme definition.
            m_ui->liste_deroulante_categorie->addItem(
                QIcon(Composants::pastille_categorie(categorie.couleur,
                                                     DeleguePastille::COTE_PASTILLE)),
                categorie.nom, categorie.id);
        }
    }

    if (m_liste_etiquettes != nullptr) {
        // Valeur neutre en tete, comme les autres listes : sans elle, on ne pourrait pas
        // revenir a « toutes les etiquettes ».
        m_liste_etiquettes->addItem(tr("Toutes les étiquettes"), 0);
        if (m_etiquettes != nullptr) {
            const QList<Etiquette> liste = m_etiquettes->lister();
            for (const Etiquette &etiquette : liste) {
                // Le nom precede du # : le meme signe que dans le tableau et le dialogue.
                m_liste_etiquettes->addItem(DelegueEtiquettes::libelle(etiquette.nom),
                                            etiquette.id);
            }
        }
        // Sans etiquette dans la base, le critere n'a rien a offrir : il est desactive
        // plutot que propose vide.
        m_liste_etiquettes->setEnabled(m_liste_etiquettes->count() > 1);
    }

    m_ui->liste_deroulante_type->addItem(tr("Tous les types"), int(TypeFiltre::tous));
    m_ui->liste_deroulante_type->addItem(tr("Revenus"), int(TypeFiltre::revenu));
    m_ui->liste_deroulante_type->addItem(tr("Dépenses"), int(TypeFiltre::depense));
}

void BarreFiltres::activer_dates()
{
    m_ui->selecteur_date_min->setEnabled(m_ui->case_date_min->isChecked());
    m_ui->selecteur_date_max->setEnabled(m_ui->case_date_max->isChecked());
}

LectureBorne BarreFiltres::lire_borne(const QString &texte, qint64 *valeur) const
{
    if (texte.trimmed().isEmpty()) {
        return LectureBorne::absente;
    }

    bool lisible = false;
    const qint64 montant = lire_montant(texte, &lisible);
    if (!lisible || montant < 0) {
        return LectureBorne::illisible;
    }

    *valeur = montant;
    return LectureBorne::lisible;
}

bool BarreFiltres::lire_filtre(FiltreTransactions *filtre, QString *erreur) const
{
    FiltreTransactions lu;

    // Le texte fait partie du filtre depuis le lot L7 : la page le passe au service, qui
    // le compare sans casse ni accents (M6-S1). Pas de trim() ici : c'est le service qui
    // normalise les espaces (mots_de_recherche), une seule fois, a un seul endroit.
    lu.texte = m_ui->champ_texte->text();

    lu.compte_id = m_ui->liste_deroulante_compte->currentData().toInt();
    lu.categorie_id = m_ui->liste_deroulante_categorie->currentData().toInt();
    lu.etiquette_id = m_liste_etiquettes != nullptr
                          ? m_liste_etiquettes->currentData().toInt()
                          : 0;
    lu.type = TypeFiltre(m_ui->liste_deroulante_type->currentData().toInt());

    // Une date sans sa case cochee n'est pas un critere : c'est tout l'interet des cases.
    if (m_ui->case_date_min->isChecked()) {
        lu.date_min = m_ui->selecteur_date_min->date();
    }
    if (m_ui->case_date_max->isChecked()) {
        lu.date_max = m_ui->selecteur_date_max->date();
    }

    qint64 minimum = 0;
    const LectureBorne borne_min = lire_borne(m_ui->champ_montant_min->text(), &minimum);
    if (borne_min == LectureBorne::illisible) {
        if (erreur != nullptr) {
            *erreur = tr("Le montant minimum doit être un nombre entier.");
        }
        return false;
    }
    if (borne_min == LectureBorne::lisible) {
        lu.montant_min = minimum;
    }

    qint64 maximum = 0;
    const LectureBorne borne_max = lire_borne(m_ui->champ_montant_max->text(), &maximum);
    if (borne_max == LectureBorne::illisible) {
        if (erreur != nullptr) {
            *erreur = tr("Le montant maximum doit être un nombre entier.");
        }
        return false;
    }
    if (borne_max == LectureBorne::lisible) {
        lu.montant_max = maximum;
    }

    *filtre = lu;
    return true;
}

FiltreTransactions BarreFiltres::filtre() const
{
    // Version silencieuse : un montant illisible est purement ignore. La page n'est
    // appelee que sur un filtre lisible (emettre_filtre), donc ce cas ne la concerne pas.
    FiltreTransactions lu;
    lire_filtre(&lu, nullptr);
    return lu;
}

QString BarreFiltres::texte() const
{
    return m_ui->champ_texte->text();
}

void BarreFiltres::afficher_erreur(const QString &message)
{
    m_ui->etiquette_erreur->setText(message);
    m_ui->etiquette_erreur->setVisible(!message.isEmpty());
}

void BarreFiltres::afficher_resume(int visibles, int total)
{
    // Deux nombres, parce que « 3 opérations » ne dit pas si c'est tout ou si un filtre
    // en cache 12. C'est la question que se pose l'utilisateur, pas celle du developpeur.
    emit resume_change(tr("%1 opération(s) affichée(s) sur %2").arg(visibles).arg(total));
}

void BarreFiltres::reinitialiser()
{
    m_jour_exact_calendrier = false;
    // Un seul rechargement a la fin : on bloque les signaux pour ne pas en annoncer dix.
    const QSignalBlocker bloque_texte(m_ui->champ_texte);
    const QSignalBlocker bloque_compte(m_ui->liste_deroulante_compte);
    const QSignalBlocker bloque_categorie(m_ui->liste_deroulante_categorie);
    const QSignalBlocker bloque_type(m_ui->liste_deroulante_type);
    const QSignalBlocker bloque_min(m_ui->selecteur_date_min);
    const QSignalBlocker bloque_max(m_ui->selecteur_date_max);
    const QSignalBlocker bloque_case_min(m_ui->case_date_min);
    const QSignalBlocker bloque_case_max(m_ui->case_date_max);
    const QSignalBlocker bloque_montant_min(m_ui->champ_montant_min);
    const QSignalBlocker bloque_montant_max(m_ui->champ_montant_max);
    const QSignalBlocker bloque_etiquette(m_liste_etiquettes);

    m_minuterie_texte.stop();
    m_ui->champ_texte->clear();
    m_ui->liste_deroulante_compte->setCurrentIndex(0);
    m_ui->liste_deroulante_categorie->setCurrentIndex(0);
    m_ui->liste_deroulante_type->setCurrentIndex(0);
    if (m_liste_etiquettes != nullptr) {
        m_liste_etiquettes->setCurrentIndex(0);
    }
    m_ui->case_date_min->setChecked(false);
    m_ui->case_date_max->setChecked(false);
    m_ui->selecteur_date_min->setDate(QDate::currentDate());
    m_ui->selecteur_date_max->setDate(QDate::currentDate());
    m_ui->champ_montant_min->clear();
    m_ui->champ_montant_max->clear();
    m_erreur_de_saisie = false;
    afficher_erreur(QString());
    activer_dates();
    // Plus rien a reinitialiser : le bouton le dit, au lieu de rester cliquable et muet.
    m_ui->bouton_reinitialiser->setEnabled(a_des_filtres());
    // Sprint 03 : le libelle revient a « Filtres » — un compteur qui resterait a 3 apres
    // une remise a zero serait un mensonge. La zone, elle, reste ouverte : l'utilisateur
    // est en train de la regarder.
    mettre_a_jour_bouton_filtres();
}

// --- Sprint 03 : replier les filtres avances ---------------------------------
void BarreFiltres::installer_bouton_filtres()
{
    if (m_bouton_filtres != nullptr) {
        return;   // deja installe : rien a refaire (idempotente)
    }

    // Le bouton prend place dans la ligne de recherche, a GAUCHE de « Reinitialiser » :
    // c'est la ligne qui reste toujours visible, donc l'endroit d'ou l'on peut rouvrir.
    m_bouton_filtres = new QPushButton(this);
    m_bouton_filtres->setObjectName(QStringLiteral("bouton_filtres"));
    m_bouton_filtres->setCheckable(true);
    // Variante secondaire : il commande un affichage, il ne cree rien (le bouton principal
    // de la page est « Ajouter », et deux boutons pleins dans la meme barre se disputent
    // l'oeil). Il reste un vrai bouton : Tab l'atteint, Espace et Entree le declenchent.
    Composants::habiller_bouton(m_bouton_filtres, Composants::Variante::Secondaire);
    const int position = m_ui->ligne_texte->indexOf(m_ui->bouton_reinitialiser);
    m_ui->ligne_texte->insertWidget(position >= 0 ? position : m_ui->ligne_texte->count(),
                                    m_bouton_filtres);

    // Un seul objet a masquer : le conteneur des deux lignes de criteres. Les widgets du
    // .ui y entrent sans etre recrees (voir deplacer_contenu).
    m_zone_filtres_avances = new QWidget(this);
    m_zone_filtres_avances->setObjectName(QStringLiteral("zone_filtres_avances"));
    auto *colonne = new QVBoxLayout(m_zone_filtres_avances);
    colonne->setContentsMargins(0, 0, 0, 0);
    colonne->setSpacing(m_ui->verticalLayout->spacing());

    // On note la place de la premiere ligne AVANT de la retirer, pour que le conteneur
    // arrive exactement la : entre la recherche et le message d'erreur.
    const int index = m_ui->verticalLayout->indexOf(m_ui->ligne_listes);
    // Les DEUX LIGNES ELLES-MEMES entrent dans le conteneur, pas leur contenu : une
    // QHBoxLayout se reparente telle quelle (addLayout en prend possession ; elle garde ses
    // widgets, ses espacements et ses etirements). Verser les widgets un a un dans la
    // QVBoxLayout ferait de chaque etiquette et de chaque champ une ligne a part : essaye,
    // et le rendu etait un mille-feuille de traits de 1 px de haut. Rien n'est detruit :
    // m_ui->ligne_listes et m_ui->ligne_montants restent valides, seulement ranges ailleurs.
    m_ui->verticalLayout->removeItem(m_ui->ligne_listes);
    m_ui->verticalLayout->removeItem(m_ui->ligne_montants);
    // La ligne du message suit : « Le montant minimum doit etre un nombre entier » parle
    // d'un champ de la zone. Restee dehors, elle survivrait au repli et reprocherait une
    // saisie que l'utilisateur ne voit plus.
    m_ui->verticalLayout->removeItem(m_ui->ligne_messages);
    colonne->addLayout(m_ui->ligne_listes);
    // Sprint 08 : la ligne du critere etiquette, entre les listes et les montants. Elle est
    // dans le conteneur repliable comme les autres : replier ne perd donc pas le critere.
    if (m_ligne_etiquette != nullptr) {
        colonne->addWidget(m_ligne_etiquette);
    }
    colonne->addLayout(m_ui->ligne_montants);
    colonne->addLayout(m_ui->ligne_messages);
    m_ui->verticalLayout->insertWidget(index >= 0 ? index : m_ui->verticalLayout->count(),
                                       m_zone_filtres_avances);

    connect(m_bouton_filtres, &QPushButton::toggled, this,
            &BarreFiltres::definir_filtres_avances_visibles);
    // Un montant tape change le compteur AVANT l'annonce du filtre (qui attend la fin de
    // la saisie) : le libelle dit ce qui est saisi, le tableau dit ce qui est applique.
    connect(m_ui->champ_montant_min, &QLineEdit::textChanged, this,
            &BarreFiltres::mettre_a_jour_bouton_filtres);
    connect(m_ui->champ_montant_max, &QLineEdit::textChanged, this,
            &BarreFiltres::mettre_a_jour_bouton_filtres);
    // Entree : voir eventFilter() plus bas. Espace est deja traite par QPushButton.
    m_bouton_filtres->installEventFilter(this);

    // Replié au depart : l'utilisateur ouvre la page pour VOIR SES OPERATIONS, pas pour
    // remplir sept criteres. Ses filtres restent poses, le compteur les rappelle.
    definir_filtres_avances_visibles(false);
}

bool BarreFiltres::eventFilter(QObject *objet, QEvent *evenement)
{
    if (objet == m_bouton_filtres && evenement->type() == QEvent::KeyPress) {
        const int touche = static_cast<QKeyEvent *>(evenement)->key();
        if (touche == Qt::Key_Return || touche == Qt::Key_Enter) {
            m_bouton_filtres->click();
            return true;   // traite : l'evenement ne va pas plus loin
        }
    }
    return QWidget::eventFilter(objet, evenement);
}

bool BarreFiltres::filtres_avances_visibles() const
{
    return m_zone_filtres_avances != nullptr && !m_zone_filtres_avances->isHidden();
}

void BarreFiltres::definir_filtres_avances_visibles(bool visibles)
{
    if (m_zone_filtres_avances == nullptr) {
        return;   // pas encore installe : la barre est celle d'avant le sprint 03
    }

    m_zone_filtres_avances->setVisible(visibles);
    if (m_bouton_filtres != nullptr) {
        const QSignalBlocker bloque(m_bouton_filtres);   // pas de retour par toggled()
        m_bouton_filtres->setChecked(visibles);
    }
    mettre_a_jour_bouton_filtres();

    // Le focus ne doit pas rester dans une zone qu'on vient de fermer : sinon Tab repart
    // d'un widget invisible et l'utilisateur croit le clavier perdu (meme piege que les
    // zones reconstruites du dock, le 09/12).
    if (!visibles && m_bouton_filtres != nullptr && m_zone_filtres_avances->isAncestorOf(focusWidget())) {
        m_bouton_filtres->setFocus(Qt::OtherFocusReason);
    }
}

void BarreFiltres::mettre_a_jour_bouton_filtres()
{
    if (m_bouton_filtres == nullptr) {
        return;
    }

    const int nombre = nombre_criteres_avances();
    // « Filtres · 2 » : le chiffre dit qu'il se passe quelque chose d'invisible. Sans lui,
    // un filtre pose et replie serait un tableau inexplicablement court.
    m_bouton_filtres->setText(nombre > 0 ? tr("Filtres · %1").arg(nombre) : tr("Filtres"));
    m_bouton_filtres->setToolTip(filtres_avances_visibles() ? tr("Masquer les filtres avancés")
                                                            : tr("Afficher les filtres avancés"));
    m_bouton_filtres->setAccessibleName(tr("Filtres avancés"));
    m_bouton_filtres->setAccessibleDescription(
        nombre > 0 ? tr("%1 critère(s) de filtre posé(s)").arg(nombre)
                   : tr("Aucun critère de filtre avancé"));
}

QPushButton *BarreFiltres::bouton_filtres() const
{
    return m_bouton_filtres;
}

QVector<bool> BarreFiltres::criteres_avances() const
{
    // L'etat par defaut est celui du constructeur : « Tous » partout, dates decochees,
    // montants vides. Tout ecart est un critere — y compris une date cochee sans
    // changement de valeur, parce que c'est bien elle qui filtre.
    QVector<bool> poses;
    poses.reserve(8);
    // Sprint 08 : le critere etiquette est le huitieme. « Filtres · N » le compte donc
    // comme les autres, sans une seconde definition du nombre de criteres.
    poses << (m_liste_etiquettes != nullptr && m_liste_etiquettes->currentIndex() > 0)
          << (m_ui->liste_deroulante_compte->currentIndex() > 0)
          << (m_ui->liste_deroulante_categorie->currentIndex() > 0)
          << (m_ui->liste_deroulante_type->currentIndex() > 0)
          << m_ui->case_date_min->isChecked()
          << m_ui->case_date_max->isChecked()
          << !m_ui->champ_montant_min->text().isEmpty()
          << !m_ui->champ_montant_max->text().isEmpty();
    return poses;
}

int BarreFiltres::nombre_criteres_avances() const
{
    int nombre = 0;
    for (bool pose : criteres_avances()) {
        if (pose) {
            ++nombre;
        }
    }
    if (m_jour_exact_calendrier && m_ui->case_date_min->isChecked()
        && m_ui->case_date_max->isChecked()
        && m_ui->selecteur_date_min->date() == m_ui->selecteur_date_max->date()) {
        --nombre; // une date exacte est un seul filtre, malgré ses deux bornes SQL
    }
    return nombre;
}

bool BarreFiltres::a_des_filtres() const
{
    // Le texte est un filtre, mais pas un critere AVANCE : il reste visible, replie ou non.
    // Il est donc compte ici et pas dans nombre_criteres_avances().
    if (!m_ui->champ_texte->text().isEmpty()) {
        return true;
    }
    for (bool pose : criteres_avances()) {
        if (pose) {
            return true;
        }
    }
    return false;
}

void BarreFiltres::emettre_filtre()
{
    // Si une frappe est encore en attente, ce filtre-ci contient deja son texte : inutile
    // de laisser la minuterie emettre une seconde fois.
    m_minuterie_texte.stop();

    FiltreTransactions filtre;
    QString erreur;
    if (!lire_filtre(&filtre, &erreur)) {
        // Rien n'est annonce : le tableau garde son contenu, le message dit pourquoi.
        m_erreur_de_saisie = true;
        // SPRINT 03 : le champ fautif est un montant, donc il est dans la zone repliee.
        // Afficher le reproche sans ouvrir la zone laisserait l'utilisateur devant une
        // phrase sans champ pour la corriger. On ouvre, puis on montre.
        definir_filtres_avances_visibles(true);
        afficher_erreur(erreur);
        return;
    }

    // On n'efface QUE notre propre message : un refus du service (RM-R1) est efface par
    // la page, quand elle a valide le nouveau filtre.
    if (m_erreur_de_saisie) {
        m_erreur_de_saisie = false;
        afficher_erreur(QString());
    }
    // L'etat du bouton suit les criteres, au meme moment que le filtre : une seule regle,
    // un seul endroit.
    m_ui->bouton_reinitialiser->setEnabled(a_des_filtres());
    mettre_a_jour_bouton_filtres();
    emit filtre_modifie();
}

void BarreFiltres::sur_texte_modifie()
{
    // Relance la pause a chaque lettre : seule la derniere compte.
    m_minuterie_texte.start();
}

void BarreFiltres::sur_critere_modifie()
{
    m_jour_exact_calendrier = false;
    activer_dates();
    emettre_filtre();
}

void BarreFiltres::sur_reinitialiser()
{
    reinitialiser();
    // EX-R3 : la liste complete revient, et l'annonce part une seule fois.
    emit filtre_modifie();
}

void BarreFiltres::sur_ce_mois()
{
    const QDate aujourd_hui = QDate::currentDate();
    {
        const QSignalBlocker bloque(m_ui->case_date_min);
        m_ui->case_date_min->setChecked(true);
        m_ui->selecteur_date_min->setDate(QDate(aujourd_hui.year(), aujourd_hui.month(), 1));
    }
    {
        const QSignalBlocker bloque(m_ui->case_date_max);
        m_ui->case_date_max->setChecked(true);
        m_ui->selecteur_date_max->setDate(QDate(aujourd_hui.year(), aujourd_hui.month(),
                                            aujourd_hui.daysInMonth()));
    }
    activer_dates();
    emettre_filtre();
}

void BarreFiltres::sur_mois_dernier()
{
    const QDate aujourd_hui = QDate::currentDate();
    const QDate premier = QDate(aujourd_hui.year(), aujourd_hui.month(), 1).addMonths(-1);
    {
        const QSignalBlocker bloque(m_ui->case_date_min);
        m_ui->case_date_min->setChecked(true);
        m_ui->selecteur_date_min->setDate(premier);
    }
    {
        const QSignalBlocker bloque(m_ui->case_date_max);
        m_ui->case_date_max->setChecked(true);
        m_ui->selecteur_date_max->setDate(
            QDate(premier.year(), premier.month(), premier.daysInMonth()));
    }
    activer_dates();
    emettre_filtre();
}

// Une date exacte remplace les autres critères : un seul signal et un seul filtre visible.
void BarreFiltres::filtrer_sur_jour(const QDate &date)
{
    if (!date.isValid()) {
        return;
    }
    reinitialiser();
    {
        const QSignalBlocker min_date(m_ui->selecteur_date_min);
        const QSignalBlocker max_date(m_ui->selecteur_date_max);
        const QSignalBlocker min_case(m_ui->case_date_min);
        const QSignalBlocker max_case(m_ui->case_date_max);
        m_ui->selecteur_date_min->setDate(date);
        m_ui->selecteur_date_max->setDate(date);
        m_ui->case_date_min->setChecked(true);
        m_ui->case_date_max->setChecked(true);
    }
    m_jour_exact_calendrier = true;
    activer_dates();
    emettre_filtre();
}
