// ----------------------------------------------------------------------------
// barre_filtres.cpp
// Role : implementation de barre_filtres.h.
// Module : M6 (recherche et filtres)   Auteur : Stane   Date : 03/12/2026 (lot L7)
// ----------------------------------------------------------------------------
#include "barre_filtres.h"
#include "ui_barre_filtres.h"

#include <QCheckBox>
#include <QComboBox>
#include <QIcon>
#include <QDate>
#include <QDateEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "core/formatage_montant.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "ui/composants.h"
#include "ui/delegues/delegue_pastille.h"
#include "ui/theme.h"

namespace {
// Pause, en millisecondes, apres la derniere lettre tapee avant de lancer la recherche :
// assez courte pour paraitre immediate, assez longue pour ne pas relancer a chaque touche.
// Nommee (RT-15) : jamais 300 en clair dans le code.
const int DELAI_TEXTE_MS = 300;
}  // namespace

BarreFiltres::BarreFiltres(ServiceCompte *comptes, ServiceCategorie *categories,
                           QWidget *parent)
    : QWidget(parent)
    , m_ui(new Ui::BarreFiltres)
    , m_comptes(comptes)
    , m_categories(categories)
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

    // BO-3 (CO-9) : la liste des categories porte la pastille de chacune. Le delegue est pose
    // une fois ; les icones sont reposees a chaque remplissage (rafraichir_listes() y repasse).
    m_ui->liste_deroulante_categorie->setItemDelegate(
        new DeleguePastille(m_ui->liste_deroulante_categorie));
    m_ui->liste_deroulante_categorie->setIconSize(
        QSize(DeleguePastille::COTE_PASTILLE, DeleguePastille::COTE_PASTILLE));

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

    // Vider puis remplir : sans le clear(), chaque rechargement doublerait les entrees.
    // Les signaux sont bloques pour qu'un rechargement n'annonce pas trois filtres.
    {
        const QSignalBlocker bloque_compte(m_ui->liste_deroulante_compte);
        const QSignalBlocker bloque_categorie(m_ui->liste_deroulante_categorie);
        const QSignalBlocker bloque_type(m_ui->liste_deroulante_type);

        m_ui->liste_deroulante_compte->clear();
        m_ui->liste_deroulante_categorie->clear();
        m_ui->liste_deroulante_type->clear();
        remplir_listes();

        // findData rend -1 quand la ligne a disparu : on retombe alors sur l'entree 0,
        // qui est la valeur neutre (c'est exactement ce que demande R-17).
        const int ligne_compte = m_ui->liste_deroulante_compte->findData(compte_id);
        m_ui->liste_deroulante_compte->setCurrentIndex(ligne_compte >= 0 ? ligne_compte : 0);

        const int ligne_categorie = m_ui->liste_deroulante_categorie->findData(categorie_id);
        m_ui->liste_deroulante_categorie->setCurrentIndex(ligne_categorie >= 0 ? ligne_categorie : 0);

        const int ligne_type = m_ui->liste_deroulante_type->findData(type);
        m_ui->liste_deroulante_type->setCurrentIndex(ligne_type >= 0 ? ligne_type : 0);
    }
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

    m_minuterie_texte.stop();
    m_ui->champ_texte->clear();
    m_ui->liste_deroulante_compte->setCurrentIndex(0);
    m_ui->liste_deroulante_categorie->setCurrentIndex(0);
    m_ui->liste_deroulante_type->setCurrentIndex(0);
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
}

bool BarreFiltres::a_des_filtres() const
{
    // L'etat par defaut est celui du constructeur : champ vide, « Tous » partout, dates
    // decochees, montants vides. Tout ecart est un filtre — y compris une date cochee sans
    // changement de valeur, parce que c'est bien elle qui filtre.
    return !m_ui->champ_texte->text().isEmpty()
           || m_ui->liste_deroulante_compte->currentIndex() > 0
           || m_ui->liste_deroulante_categorie->currentIndex() > 0
           || m_ui->liste_deroulante_type->currentIndex() > 0
           || m_ui->case_date_min->isChecked()
           || m_ui->case_date_max->isChecked()
           || !m_ui->champ_montant_min->text().isEmpty()
           || !m_ui->champ_montant_max->text().isEmpty();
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
    emit filtre_modifie();
}

void BarreFiltres::sur_texte_modifie()
{
    // Relance la pause a chaque lettre : seule la derniere compte.
    m_minuterie_texte.start();
}

void BarreFiltres::sur_critere_modifie()
{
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
