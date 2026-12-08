// ----------------------------------------------------------------------------
// audit_ergonomie.cpp
// Role : mesurer, a l'ecran et sans intervention humaine, trois choses que les tests du
//        produit ne voient pas :
//          1. chaque bouton de chaque page a-t-il au moins un destinataire sur clicked() ?
//          2. apres avoir enregistre une operation, la navigation repond-elle encore ?
//          3. le bouton « Reinitialiser » de la barre de filtres produit-il un effet visible ?
// Module : phase « commandes mortes »   Auteur : Stane   Date : 09/12/2026
// ----------------------------------------------------------------------------
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDebug>
#include <QDialog>
#include <QFile>
#include <QDir>
#include <QElapsedTimer>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableView>
#include <QThread>
#include <QTimer>
#include <QToolButton>

#include "core/contexte_application.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "ui/fenetre_principale.h"
#include "ui/widgets/barre_navigation.h"
#include "ui/theme.h"

static int g_pass = 0;
static int g_fail = 0;

static void verdict(bool ok, const QString &libelle, const QString &detail = QString())
{
    if (ok) {
        ++g_pass;
        qInfo().noquote() << "PASS" << libelle << (detail.isEmpty() ? QString() : "-> " + detail);
    } else {
        ++g_fail;
        qInfo().noquote() << "FAIL" << libelle << (detail.isEmpty() ? QString() : "-> " + detail);
    }
}

static void attendre(int ms = 60)
{
    QElapsedTimer chrono;
    chrono.start();
    while (chrono.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(2);
    }
}

// Un bouton est « vivant » si le cliquer change quelque chose a l'ecran. C'est la seule
// definition qui ne mente pas : un bouton peut avoir un destinataire et ne rien faire de
// visible, et un bouton peut etre beau, visible, et n'avoir aucun destinataire.
//
// L'empreinte decrit tout ce qu'un utilisateur peut voir : l'existence d'une fenetre modale,
// le nombre de fenetres, et pour chaque widget son nom, sa visibilite, son activabilite, son
// texte, sa case, son index courant, son nombre de lignes.
static QString empreinte(QWidget *racine)
{
    QStringList morceaux;
    morceaux << QStringLiteral("modales=%1").arg(QApplication::topLevelWidgets().size());
    if (QWidget *modale = QApplication::activeModalWidget()) {
        morceaux << QStringLiteral("modale-active=%1").arg(modale->objectName());
    }
    const QList<QWidget *> tous = racine->findChildren<QWidget *>();
    for (QWidget *widget : tous) {
        if (widget->objectName().isEmpty() && widget->findChildren<QWidget *>().size() > 0) {
            continue;   // conteneurs anonymes : ils n'apportent rien a l'empreinte
        }
        QString description = QStringLiteral("%1/%2:%3%4")
                                  .arg(QString::fromLatin1(widget->metaObject()->className()),
                                       widget->objectName(),
                                       widget->isVisible() ? QStringLiteral("1") : QStringLiteral("0"),
                                       widget->isEnabled() ? QStringLiteral("1") : QStringLiteral("0"));
        if (auto *etiquette = qobject_cast<QLabel *>(widget)) {
            description += QLatin1Char('|') + etiquette->text();
        } else if (auto *champ = qobject_cast<QLineEdit *>(widget)) {
            description += QLatin1Char('|') + champ->text();
        } else if (auto *bouton = qobject_cast<QAbstractButton *>(widget)) {
            description += QLatin1Char('|') + bouton->text()
                           + (bouton->isCheckable() ? (bouton->isChecked() ? QStringLiteral("~1")
                                                                           : QStringLiteral("~0"))
                                                    : QString());
        } else if (auto *liste = qobject_cast<QComboBox *>(widget)) {
            description += QStringLiteral("|%1:%2").arg(liste->currentIndex()).arg(liste->currentText());
        } else if (auto *date = qobject_cast<QDateEdit *>(widget)) {
            description += QLatin1Char('|') + date->date().toString(Qt::ISODate);
        } else if (auto *vue = qobject_cast<QAbstractItemView *>(widget)) {
            description += QStringLiteral("|%1").arg(vue->model() != nullptr ? vue->model()->rowCount() : -1);
        }
        morceaux << description;
    }
    return morceaux.join(QLatin1Char('\n'));
}

static QString nommer(QAbstractButton *bouton)
{
    QString nom = bouton->objectName();
    if (nom.isEmpty()) {
        nom = QStringLiteral("(sans nom)");
    }
    return QStringLiteral("%1 « %2 »").arg(nom, bouton->text().isEmpty() ? QStringLiteral("(sans texte)") : bouton->text());
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("IFRI-G16"));
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));
    application.setStyleSheet(Theme::feuille_de_style());

    const QString dossier = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("/tmp/audit_ergonomie");
    QDir().mkpath(dossier);
    const QString chemin_base = dossier + QStringLiteral("/audit.db");
    QFile::remove(chemin_base);

    GestionnaireBase base;
    const Resultat ouverture = base.ouvrir(chemin_base);
    if (!ouverture.est_succes()) {
        qCritical() << "base impossible :" << ouverture.message();
        return 2;
    }

    DepotCompte depot_comptes(&base);
    DepotTransaction depot_transactions(&base);
    DepotCategorie depot_categories(&base);
    DepotBudget depot_budgets(&base);
    DepotParametre depot_parametres(&base);

    ServiceCompte service_comptes(&depot_comptes, &depot_transactions, &base);
    ServiceCategorie service_categories(&depot_categories, &depot_transactions, &base);
    ServiceTransaction service_transactions(&depot_transactions, &depot_comptes, &depot_categories);
    ServiceParametres service_parametres(&depot_parametres);
    ServiceBudget service_budgets(&depot_budgets, &depot_transactions, &service_parametres, &base,
                                  &depot_categories);
    ServiceDonnees service_donnees(&base, &depot_comptes, &depot_transactions, &depot_budgets,
                                   &depot_categories);

    // Un compte et une operation existante : sans compte, « Ajouter » refuse (R1) et le
    // scenario ne mesurerait rien.
    service_comptes.creer(QStringLiteral("Courant"), 50000);

    ContexteApplication contexte;
    contexte.chemin_base = chemin_base;
    contexte.base = &base;
    contexte.est_base_ouverte = true;
    contexte.version_schema = base.version_schema();
    contexte.depot_comptes = &depot_comptes;
    contexte.depot_transactions = &depot_transactions;
    contexte.depot_categories = &depot_categories;
    contexte.depot_budgets = &depot_budgets;
    contexte.depot_parametres = &depot_parametres;
    contexte.comptes = &service_comptes;
    contexte.categories = &service_categories;
    contexte.transactions = &service_transactions;
    contexte.budgets = &service_budgets;
    contexte.donnees = &service_donnees;
    contexte.parametres = &service_parametres;

    FenetrePrincipale fenetre(contexte);
    fenetre.resize(1100, 720);
    fenetre.show();
    attendre(200);

    auto *pile = fenetre.findChild<QStackedWidget *>();
    if (pile == nullptr) {
        qCritical() << "aucune pile de pages : impossible de mesurer";
        return 2;
    }

    // --- 1. Les destinations du dock -------------------------------------------------
    // Les zones cliquables du dock sont des QToolButton enfants de la barre de navigation :
    // les chercher dans TOUTE la fenetre ramenerait aussi les boutons « effacer » des champs
    // de saisie, et l'ordre ne serait plus celui de l'ecran.
    auto *barre = fenetre.findChild<BarreNavigation *>();
    // Les zones du dock sont DETRUITES et RECREEES a chaque changement de pastille : un
    // pointeur garde d'un tour a l'autre designe un bouton mort. On les relit donc a chaque
    // fois — c'est aussi ce que fait l'utilisateur, qui clique ce qu'il voit.
    auto zones_du_dock = [&fenetre]() {
        QList<QAbstractButton *> liste;
        if (auto *b = fenetre.findChild<BarreNavigation *>()) {
            for (QToolButton *bouton : b->findChildren<QToolButton *>()) {
                if (!bouton->text().isEmpty()) {
                    liste.append(bouton);
                }
            }
        }
        return liste;
    };
    QList<QAbstractButton *> destinations;
    if (barre != nullptr) {
        for (QToolButton *bouton : barre->findChildren<QToolButton *>()) {
            if (!bouton->text().isEmpty()) {
                destinations.append(bouton);
            }
        }
    }
    verdict(destinations.size() >= 6, QStringLiteral("le dock porte au moins 6 destinations"),
            QStringLiteral("%1 trouvee(s)").arg(destinations.size()));

    // Ferme toute fenetre modale ouverte par un clic d'audit : on ne detruit rien, on annule.
    auto annuler_la_modale = []() {
        // reject() d'abord : il fonctionne pour QDialog comme pour QFileDialog, alors qu'un
        // bouton « Annuler » depend de la langue du systeme (« Cancel » en anglais).
        if (QWidget *modale = QApplication::activeModalWidget()) {
            if (auto *dialogue = qobject_cast<QDialog *>(modale)) {
                dialogue->reject();
                return;
            }
            for (QPushButton *bouton : modale->findChildren<QPushButton *>()) {
                if (bouton->text().contains(QStringLiteral("Annuler"), Qt::CaseInsensitive)
                    || bouton->text().contains(QStringLiteral("Non"), Qt::CaseInsensitive)) {
                    bouton->click();
                    return;
                }
            }
        }
    };

    // --- 2. Inventaire des boutons, page par page ------------------------------------
    qInfo().noquote() << "\n=== Inventaire des commandes, page par page ===";
    const int page_de_la_destination[] = { 5, 0, 1, 2, 3, 4 };
    for (int page = 0; page < pile->count(); ++page) {
        QWidget *widget = pile->widget(page);
        for (int d = 0; d < 6; ++d) {
            if (page_de_la_destination[d] == page && d < destinations.size()) {
                destinations.at(d)->click();
            }
        }
        attendre(40);
        QList<QAbstractButton *> boutons = widget->findChildren<QAbstractButton *>();
        int actifs = 0;
        for (QAbstractButton *bouton : boutons) {
            if (nommer(bouton).contains(QStringLiteral("(sans texte)")) && bouton->findChildren<QWidget *>().isEmpty()) {
                continue;  // zones invisibles du dock, etc.
            }
            if (!bouton->text().isEmpty() && bouton->isEnabled()) {
                ++actifs;
            }
        }
        qInfo().noquote() << QStringLiteral("page %1 : %2 bouton(s), %3 nomme(s) et actif(s)")
                                 .arg(page).arg(boutons.size()).arg(actifs);
    }

    // Le clic revele-t-il quelque chose ? Pour chaque bouton nomme et actif d'une page, on
    // prend l'empreinte visible, on clique, on reprend l'empreinte. Identique = aucun effet.
    // Les fenetres modales eventuelles sont annulees : l'audit ne modifie aucune donnee.
    qInfo().noquote() << "\n=== Commande par commande : le clic a-t-il un effet visible ? ===";
    int boutons_morts = 0;
    int boutons_testes = 0;
    for (int page = 0; page < pile->count(); ++page) {
        for (int d = 0; d < 6; ++d) {
            if (page_de_la_destination[d] == page && d < destinations.size()) {
                destinations.at(d)->click();
            }
        }
        attendre(60);
        QWidget *widget = pile->widget(page);
        QList<QAbstractButton *> boutons = widget->findChildren<QAbstractButton *>();
        for (QAbstractButton *bouton : boutons) {
            if (bouton->text().isEmpty() || !bouton->isEnabled() || !bouton->isVisible()) {
                continue;
            }
            if (bouton->inherits("QToolButton")) {
                continue;   // les zones du dock : elles changent de page, mesure faite plus bas
            }
            ++boutons_testes;
            const QString avant = empreinte(&fenetre);
            // Certains clics ouvrent un exec() : le programme ne rend pas la main tant que la
            // fenetre est ouverte. L'empreinte doit donc etre prise DANS la boucle du dialogue,
            // par une minuterie armee avant le clic ; et la fenetre est annulee aussitot.
            QString pendant;
            QString modale;
            bool vue = false;
            QTimer::singleShot(150, [&]() {
                if (QWidget *ouvert = QApplication::activeModalWidget()) {
                    vue = true;
                    modale = QString::fromLatin1(ouvert->metaObject()->className());
                    pendant = empreinte(&fenetre);
                    annuler_la_modale();
                }
            });
            bouton->click();
            attendre(200);
            if (!vue) {
                pendant = empreinte(&fenetre);
            }
            const bool effet = (avant != pendant) || vue;
            if (!effet) {
                ++boutons_morts;
                qInfo().noquote() << "  AUCUN EFFET VISIBLE, page" << page << ":" << nommer(bouton);
            } else if (vue) {
                qInfo().noquote() << "  effet par ouverture de" << modale << "-- page" << page << ":"
                                  << nommer(bouton);
            }
        }
    }
    verdict(boutons_morts == 0,
            QStringLiteral("toute commande visible produit un effet"),
            QStringLiteral("%1 commande(s) testee(s), %2 sans effet").arg(boutons_testes).arg(boutons_morts));

    // --- 3. Scenario : remplir une operation, puis naviguer --------------------------
    qInfo().noquote() << "\n=== Scenario : enregistrer une operation, puis changer de section ===";
    // Le dock ne suit pas l'ordre de la pile : on le designe par son texte, jamais par un
    // index suppose (c'est exactement le raccourci qui a masque un defaut pendant deux lots).
    auto destination = [&destinations](const QString &nom) -> QAbstractButton * {
        for (QAbstractButton *bouton : destinations) {
            if (bouton->text().contains(nom, Qt::CaseInsensitive)) {
                return bouton;
            }
        }
        return nullptr;
    };
    QAbstractButton *vers_transactions = destination(QStringLiteral("Transactions"));
    QAbstractButton *vers_comptes = destination(QStringLiteral("Comptes"));
    verdict(vers_transactions != nullptr && vers_comptes != nullptr,
            QStringLiteral("les deux destinations du scenario existent"));
    vers_transactions->click();
    attendre(80);
    verdict(pile->currentIndex() == 1, QStringLiteral("la page Transactions s'ouvre"),
            QStringLiteral("index = %1").arg(pile->currentIndex()));

    QPushButton *ajouter = nullptr;
    for (QPushButton *bouton : pile->currentWidget()->findChildren<QPushButton *>()) {
        if (bouton->text().compare(QStringLiteral("Ajouter"), Qt::CaseInsensitive) == 0) {
            ajouter = bouton;
            break;
        }
    }
    verdict(ajouter != nullptr, QStringLiteral("le bouton « Ajouter » existe"));

    // Le dialogue est modal : il faut le piloter pendant que exec() tourne.
    QTimer::singleShot(150, [&fenetre]() {
        QWidget *modal = QApplication::activeModalWidget();
        if (modal == nullptr) {
            qInfo().noquote() << "  (aucune fenetre modale trouvee)";
            return;
        }
        const QList<QLineEdit *> champs = modal->findChildren<QLineEdit *>();
        QStringList noms;
        for (QLineEdit *champ : champs) {
            noms << QStringLiteral("%1=%2").arg(champ->objectName(), champ->text());
        }
        qInfo().noquote() << "  dialogue =" << QString::fromLatin1(modal->metaObject()->className())
                          << "| champs :" << noms.join(QStringLiteral(", "));
        for (QLineEdit *champ : champs) {
            if (champ->objectName() == QStringLiteral("champ_montant")) {
                champ->setText(QStringLiteral("7500"));
            } else if (champ->objectName() == QStringLiteral("champ_description")) {
                champ->setText(QStringLiteral("Audit ergonomie"));
            }
        }
        auto *valider = modal->findChild<QPushButton *>(QStringLiteral("bouton_valider"));
        qInfo().noquote() << "  bouton valider trouve =" << (valider != nullptr)
                          << "| actif =" << (valider != nullptr && valider->isEnabled());
        if (valider != nullptr) {
            valider->click();
        }
        // Filet de securite : si la fenetre est encore ouverte 600 ms plus tard, on l'annule
        // pour que l'audit ne reste pas bloque dans exec().
        QTimer::singleShot(600, []() {
            if (QWidget *restante = QApplication::activeModalWidget()) {
                qInfo().noquote() << "  la fenetre ne s'est pas fermee : annulee par l'audit";
                if (auto *dialogue = qobject_cast<QDialog *>(restante)) {
                    dialogue->reject();
                }
            }
        });
    });
    if (ajouter != nullptr) {
        ajouter->click();   // ouvre le dialogue en modal, puis le ferme
    }
    attendre(300);
    verdict(QApplication::activeModalWidget() == nullptr,
            QStringLiteral("le dialogue s'est ferme apres l'enregistrement"));
    const int nombre_operations = service_transactions.rechercher(FiltreTransactions()).size();
    verdict(nombre_operations >= 1, QStringLiteral("l'operation est enregistree"),
            QStringLiteral("%1 operation(s) en base").arg(nombre_operations));

    // La capture de l'etat apres enregistrement : c'est la preuve visuelle que la page a
    // suivi et que la fenetre est vivante (le dock, lui, se mesure par les clics).
    fenetre.grab().save(dossier + QStringLiteral("/apres_operation.png"));

    // Le tableau de bord doit avoir suivi : ses trois chiffres sont des LABELS de la page 5,
    // qu'on peut lire meme quand elle n'est pas affichee. S'ils n'ont pas bouge, c'est que la
    // page n'ecoute pas les signaux du service.
    QWidget *tableau = pile->widget(5);
    auto texte_du_tableau = [tableau](const char *nom) {
        QLabel *etiquette = tableau->findChild<QLabel *>(QString::fromLatin1(nom));
        return etiquette != nullptr ? etiquette->text() : QStringLiteral("(absent)");
    };
    qInfo().noquote() << "  tableau de bord : total =«" << texte_du_tableau("total_depenses")
                      << "» reste =«" << texte_du_tableau("reste_a_depenser")
                      << "» dominante =«" << texte_du_tableau("categorie_dominante") << "»";
    verdict(texte_du_tableau("total_depenses") != QStringLiteral("0 FCFA"),
            QStringLiteral("le tableau de bord a suivi l'operation enregistree"),
            QStringLiteral("total affiche : « %1 »").arg(texte_du_tableau("total_depenses")));

    // Le vrai test : la navigation repond-elle encore, destination par destination ?
    const int attendus[] = { 5, 0, 1, 2, 3, 4 };   // la 1re destination du dock est la page 5
    for (int i = 0; i < 6; ++i) {
        const QList<QAbstractButton *> fraiches = zones_du_dock();
        if (i >= fraiches.size()) {
            break;
        }
        fraiches.at(i)->click();
        attendre(60);
        verdict(pile->currentIndex() == attendus[i],
                QStringLiteral("navigation vers la destination %1 (%2)").arg(i).arg(fraiches.at(i)->text()),
                QStringLiteral("index attendu %1, obtenu %2").arg(attendus[i]).arg(pile->currentIndex()));
    }

    // --- 4. Le bouton « Reinitialiser » de la barre de filtres ----------------------
    qInfo().noquote() << "\n=== Scenario : le bouton « Reinitialiser » ===";
    vers_transactions->click();
    attendre(80);
    QWidget *page_transactions = pile->currentWidget();
    auto *champ_texte = page_transactions->findChild<QLineEdit *>(QStringLiteral("champ_texte"));
    QPushButton *reinitialiser = nullptr;
    for (QPushButton *bouton : page_transactions->findChildren<QPushButton *>()) {
        if (bouton->text().compare(QStringLiteral("Réinitialiser"), Qt::CaseInsensitive) == 0) {
            reinitialiser = bouton;
            break;
        }
    }
    verdict(champ_texte != nullptr && reinitialiser != nullptr,
            QStringLiteral("la barre de filtres expose son champ et son bouton"));
    if (champ_texte != nullptr && reinitialiser != nullptr) {
        qInfo().noquote() << "  avant : bouton visible =" << reinitialiser->isVisible()
                          << "| actif =" << reinitialiser->isEnabled()
                          << "| actif =" << reinitialiser->isEnabled();
        champ_texte->setText(QStringLiteral("zzz"));
        attendre(600);   // la frappe est temporisee
        const int lignes_avant = page_transactions->findChild<QTableView *>()->model()->rowCount();
        reinitialiser->click();
        attendre(200);
        const int lignes_apres = page_transactions->findChild<QTableView *>()->model()->rowCount();
        verdict(champ_texte->text().isEmpty(), QStringLiteral("le clic vide bien le champ de recherche"),
                QStringLiteral("texte restant : « %1 »").arg(champ_texte->text()));
        verdict(lignes_apres > lignes_avant, QStringLiteral("le clic ramene les lignes filtrees"),
                QStringLiteral("%1 ligne(s) avant, %2 apres").arg(lignes_avant).arg(lignes_apres));

        // Et quand il n'y a rien a reinitialiser ? Le bouton doit-il rester actif ?
        reinitialiser->click();
        attendre(120);
        qInfo().noquote() << "  sans filtre actif : bouton actif =" << reinitialiser->isEnabled()
                          << "| resume = « "
                          << (page_transactions->findChild<QLabel *>(QStringLiteral("etiquette_resume")) != nullptr
                                  ? page_transactions->findChild<QLabel *>(QStringLiteral("etiquette_resume"))->text()
                                  : QStringLiteral("(absent)"))
                          << " »";
    }

    qInfo().noquote() << QStringLiteral("\nTOTAUX : %1 PASS, %2 FAIL").arg(g_pass).arg(g_fail);
    base.fermer();
    return g_fail == 0 ? 0 : 1;
}
