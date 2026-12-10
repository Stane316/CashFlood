// ----------------------------------------------------------------------------
// page_analyses.cpp
// Rôle : cartes d'analyse conditionnelles et calendrier thermique.
// Module : S10 (N-3, N-4)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include "page_analyses.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMap>
#include <QPushButton>
#include <QVBoxLayout>
#include <limits>
#include "core/formatage_montant.h"
#include "core/modele/filtre_transactions.h"
#include "core/services/service_analyses.h"
#include "core/services/service_categorie.h"
#include "core/services/service_transaction.h"
#include "ui/theme.h"
#include "ui/widgets/calendrier_thermique.h"

PageAnalyses::PageAnalyses(ServiceTransaction *transactions, ServiceCategorie *categories,
                           QWidget *parent)
    : QWidget(parent), m_transactions(transactions), m_categories(categories)
{
    setObjectName(QStringLiteral("page_analyses"));
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 4, 12, 4);
    layout->setSpacing(3);
    QLabel *titre = new QLabel(tr("Calendrier des dépenses · 12 mois"), this);
    Theme::appliquer_variante(titre, QStringLiteral("titreSection"));
    layout->addWidget(titre);
    m_calendrier = new CalendrierThermique(this);
    QHBoxLayout *navigation = new QHBoxLayout;
    QPushButton *precedent = new QPushButton(tr("Période précédente"), this);
    QPushButton *suivant = new QPushButton(tr("Période suivante"), this);
    precedent->setFixedHeight(32); suivant->setFixedHeight(32);
    QLabel *periode = new QLabel(this);
    precedent->setObjectName(QStringLiteral("calendrier_precedent"));
    suivant->setObjectName(QStringLiteral("calendrier_suivant"));
    periode->setObjectName(QStringLiteral("calendrier_periode"));
    precedent->setToolTip(tr("Afficher la période précédente du calendrier des dépenses."));
    suivant->setToolTip(tr("Afficher la période suivante du calendrier des dépenses."));
    navigation->addWidget(precedent); navigation->addWidget(periode, 1); navigation->addWidget(suivant);
    layout->addLayout(navigation);
    connect(precedent, &QPushButton::clicked, m_calendrier, &CalendrierThermique::periode_precedente);
    connect(suivant, &QPushButton::clicked, m_calendrier, &CalendrierThermique::periode_suivante);
    connect(m_calendrier, &CalendrierThermique::periode_visible_modifiee, this, [=]() {
        const QLocale locale(QLocale::French);
        periode->setText(tr("Du %1 au %2").arg(locale.toString(m_calendrier->debut_visible(), QLocale::ShortFormat),
                                               locale.toString(m_calendrier->fin_visible(), QLocale::ShortFormat)));
        precedent->setEnabled(m_calendrier->debut_visible() > m_calendrier->debut());
        suivant->setEnabled(m_calendrier->fin_visible() < m_calendrier->fin());
    });
    layout->addWidget(m_calendrier);
    connect(m_calendrier, &CalendrierThermique::jour_choisi, this, &PageAnalyses::jour_choisi);
    m_synthese = new QLabel(this);
    m_synthese->setObjectName(QStringLiteral("etiquette_synthese_calendrier"));
    layout->addWidget(m_synthese);
    connect(m_calendrier, &CalendrierThermique::periode_visible_modifiee, this, [this]() {
        if (!m_invalide) { m_synthese->setText(m_calendrier->synthese()); }
    });
    QLabel *legende = new QLabel(tr("Intensité : 0 contour · 1 point · 2 trait · 3 point et trait · 4 deux traits"), this);
    legende->setObjectName(QStringLiteral("etiquette_legende_calendrier"));
    layout->addWidget(legende);
    m_explication = new QLabel(this);
    m_explication->setObjectName(QStringLiteral("etiquette_analyses_vides"));
    m_explication->setWordWrap(true);
    layout->addWidget(m_explication);
    QHBoxLayout *rangee = new QHBoxLayout;
    for (int i = 0; i < 3; ++i) {
        m_cartes[i] = new QLabel(this);
        m_cartes[i]->setObjectName(QStringLiteral("carte_analyse_%1").arg(i));
        m_cartes[i]->setWordWrap(true);
        m_cartes[i]->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        m_cartes[i]->setFrameShape(QFrame::StyledPanel);
        m_cartes[i]->setMargin(6);
        m_cartes[i]->setVisible(false);
        rangee->addWidget(m_cartes[i], 1);
    }
    layout->addLayout(rangee);
    m_complement = new QLabel(this);
    m_complement->setObjectName(QStringLiteral("etiquette_analyse_complementaire"));
    m_complement->setWordWrap(true);
    m_complement->hide();
    layout->addWidget(m_complement);
    layout->addStretch(1);
    if (m_transactions) {
        connect(m_transactions, &ServiceTransaction::transactions_modifiees, this, [this]() {
            invalider();
            if (isVisible()) {
                rafraichir_si_necessaire();
            }
        });
    }
    if (m_categories) {
        connect(m_categories, &ServiceCategorie::categories_modifiees, this, [this]() {
            invalider();
            if (isVisible()) {
                rafraichir_si_necessaire();
            }
        });
    }
}
void PageAnalyses::invalider() { m_invalide = true; }
void PageAnalyses::rafraichir_si_necessaire()
{
    const QDate date = QDate::currentDate();
    if (!m_transactions || (!m_invalide && m_date_chargee == date)) {
        return;
    }
    const QDate debut = QDate(date.year(), date.month(), 1).addMonths(-11);
    QList<ActiviteJour> groupes;
    if (!m_transactions->activites_par_jour(debut, date, &groupes)) {
        m_calendrier->definir_donnees(date, QList<DepenseJour>());
        m_synthese->setText(tr("Données indisponibles."));
        m_explication->setText(tr("Impossible de lire les dépenses ; réessayez."));
        m_explication->show();
        m_complement->hide();
        for (int i = 0; i < 3; ++i) {
            m_cartes[i]->hide();
        }
        return;
    }
    // Déplier les groupes en valeurs équivalentes préserve les totaux et le compte
    // d'opérations, sans relire les transactions ni leurs étiquettes en base.
    QMap<QDate, DepenseJour> par_date;
    QMap<int, QString> noms;
    QList<Transaction> operations;
    for (const ActiviteJour &groupe : groupes) {
        noms.insert(groupe.categorie_id, groupe.categorie_nom);
        if (groupe.type == TypeTransaction::revenu) {
            DepenseJour &jour = par_date[groupe.date];
            if (groupe.montant > std::numeric_limits<qint64>::max() - jour.revenus ||
                groupe.nombre > std::numeric_limits<int>::max() - jour.nombre_revenus) {
                m_calendrier->definir_donnees(date, QList<DepenseJour>());
                m_synthese->setText(tr("Données indisponibles."));
                m_explication->setText(tr("Montants trop élevés pour calculer cette journée."));
                m_explication->show(); m_complement->hide();
                for (int i=0;i<3;++i) m_cartes[i]->hide();
                return;
            }
            jour.date = groupe.date; jour.revenus += groupe.montant; jour.nombre_revenus += groupe.nombre;
        }
        if (groupe.type == TypeTransaction::depense) {
            DepenseJour &jour = par_date[groupe.date];
            if (groupe.montant > std::numeric_limits<qint64>::max() - jour.montant ||
                groupe.nombre > std::numeric_limits<int>::max() - jour.nombre) {
                m_calendrier->definir_donnees(date, QList<DepenseJour>());
                m_synthese->setText(tr("Données indisponibles."));
                m_explication->setText(tr("Montants trop élevés pour calculer cette journée."));
                m_explication->show();
                m_complement->hide();
                for (int i = 0; i < 3; ++i) { m_cartes[i]->hide(); }
                return;
            }
            jour.date = groupe.date;
            jour.montant += groupe.montant;
            jour.nombre += groupe.nombre;
        }
        if (groupe.nombre > 100000 - operations.size()) {
            m_calendrier->definir_donnees(date, QList<DepenseJour>());
            m_synthese->setText(tr("Données indisponibles."));
            m_explication->setText(tr("Trop d'opérations pour afficher les analyses."));
            m_explication->show();
            m_complement->hide();
            for (int i = 0; i < 3; ++i) { m_cartes[i]->hide(); }
            return;
        }
        for (int i = 0; i < groupe.nombre; ++i) {
            Transaction t;
            t.date_operation = groupe.date;
            t.categorie_id = groupe.categorie_id;
            t.type = groupe.type;
            t.montant = groupe.montant / groupe.nombre + (i < groupe.montant % groupe.nombre ? 1 : 0);
            operations.append(t);
        }
    }
    m_calendrier->definir_donnees(date, par_date.values());
    m_synthese->setText(m_calendrier->synthese());
    QStringList analyses;
    if (!ServiceAnalyses::donnees_suffisantes(operations, date)) {
        m_explication->setText(tr("Pas encore assez d'opérations pour une analyse fiable — "
                                  "il en faut au moins 10 sur 15 jours."));
        m_explication->show();
    } else {
        m_explication->hide();
        const auto comparaison = ServiceAnalyses::comparer_mois(operations, date);
        if (comparaison.disponible) {
            const QString signe = comparaison.pourcentage > 0 ? QStringLiteral("+") : QString();
            analyses << tr("Dépenses à même stade\n%1%2 % vs mois précédent\n%3")
                        .arg(signe).arg(comparaison.pourcentage).arg(formater_montant(comparaison.difference));
        }
        const auto categorie = ServiceAnalyses::categorie_en_hausse(operations, date);
        if (categorie.disponible) {
            const QString nom = noms.value(categorie.id);
            if (!nom.isEmpty()) {
                analyses << tr("Poste en hausse · %1\n+%2 % à même stade\n%3")
                            .arg(nom).arg(categorie.variation.pourcentage)
                            .arg(formater_montant(categorie.variation.difference));
            }
        }
        const auto projection = ServiceAnalyses::projection_mensuelle(operations, date);
        if (projection.disponible) {
            analyses << tr("Projection de fin de mois\nÀ ce rythme : %1\nEstimation, pas une certitude")
                        .arg(formater_montant(projection.montant));
        }
        const auto jour = ServiceAnalyses::jour_plus_depensier(operations, date);
        if (jour.disponible) {
            analyses << tr("Jour de semaine le plus dépensier\n%1 · %2")
                        .arg(QLocale(QLocale::French).standaloneDayName(jour.jour_semaine), formater_montant(jour.total));
        }
        if (analyses.isEmpty()) {
            m_explication->setText(tr("Aucune analyse comparable pour cette période."));
            m_explication->show();
        }
    }
    m_complement->setVisible(analyses.size() > 3);
    m_complement->setText(analyses.size() > 3 ? analyses[3].replace(QLatin1Char('\n'), QStringLiteral(" — ")) : QString());
    for (int i = 0; i < 3; ++i) {
        m_cartes[i]->setVisible(i < analyses.size());
        m_cartes[i]->setText(i < analyses.size() ? analyses[i] : QString());
    }
    m_date_chargee = date;
    m_invalide = false;
}
