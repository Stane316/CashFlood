// ----------------------------------------------------------------------------
// captures_ecrans.cpp
// Role : banc de mesure du chantier M8-U (design I). Il construit la VRAIE fenetre, la met
//        a 1100 x 720, ouvre les cinq pages depuis la barre de navigation, ecrit une capture
//        par page et imprime les largeurs mesurees (zone de contenu, pile, tableaux et leur
//        barre de defilement horizontale).
// Module : M8-U / S8a (preuve de sortie)   Auteur : Stane   Date : 07/12/2026
// Usage  : qmake captures_ecrans.pro && make -j6 && QT_QPA_PLATFORM=offscreen ./captures_ecrans <dossier_sortie>
// Remarque : le meme fichier compile contre develop (avant) et contre la branche (apres) :
//            c'est ce qui rend les deux series de captures comparables. Il ne modifie rien :
//            il clique, il mesure, il imprime.
// ----------------------------------------------------------------------------
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QAbstractButton>
#include <QFrame>
#include <QGroupBox>
#include <QHeaderView>
#include <QLayout>
#include <QLabel>
#include <QListWidget>
#include <QProgressBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollBar>
#include <QSqlDatabase>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableView>
#include <QTextStream>
#include <QThread>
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
#include "ui/theme.h"

namespace
{
QTextStream &out()
{
    static QTextStream flux(stdout);
    // Sans cela, la console en locale C remplace les accents par des « ? » et les rapports
    // de mesure deviennent illisibles (« Cat?gories »). UTF-8, toujours.
    static bool initialise = false;
    if (!initialise)
    {
        flux.setCodec("UTF-8");
        initialise = true;
    }
    return flux;
}

// Jeu de donnees : assez de lignes pour que les deux ecrans les plus denses (Transactions,
// Budgets) montrent leur etat reel  -  une capture sur une table vide ne prouve rien.
void remplir(ServiceCompte *comptes, ServiceCategorie *categories,
             ServiceTransaction *transactions, ServiceBudget *budgets)
{
    comptes->creer(QStringLiteral("Courant"), 50000);
    comptes->creer(QStringLiteral("Épargne"), 200000);

    const QStringList noms = { "Restaurant", "Courses", "Carburant", "Loyer", "Loisirs" };
    for (const QString &nom : noms)
    {
        categories->creer(nom);
    }

    int id_compte = 0;
    for (const Compte &c : comptes->lister())
    {
        if (c.nom == QStringLiteral("Courant"))
        {
            id_compte = c.id;
        }
    }
    QVector<int> id_categories;
    for (const Categorie &c : categories->lister())
    {
        if (noms.contains(c.nom))
        {
            id_categories.append(c.id);
        }
    }
    if (id_categories.isEmpty())
    {
        id_categories.append(categories->divers().id);
    }

    // 24 operations : huit depenses par categorie, etalees sur les 24 derniers jours.
    const QStringList libelles = { "Déjeuner", "Courses du samedi", "Plein d'essence",
                                   "Loyer de décembre", "Cinéma", "Marché", "Autoroute",
                                   "Courses de la semaine" };
    for (int i = 0; i < 24; ++i)
    {
        Transaction t;
        t.compte_id = id_compte;
        t.categorie_id = id_categories.at(i % id_categories.size());
        t.type = (i % 8 == 0) ? TypeTransaction::revenu : TypeTransaction::depense;
        t.montant = 2500 + (i * 375) % 20000;
        t.date_operation = QDate::currentDate().addDays(-(i % 24));
        t.description = libelles.at(i % libelles.size());
        transactions->ajouter(t);
    }

    budgets->creer(QStringLiteral("Vie courante"), 100000, { id_categories.at(0) });
    budgets->creer(QStringLiteral("Déplacements"), 40000,
                   { id_categories.at(id_categories.size() > 2 ? 2 : 0) });

    // Une depense datee d'aujourd'hui qui fait deborder « Deplacements ». Sans elle, la
    // pastille de la barre n'a rien a dire et sa capture ne prouve rien : mesure du 07/12,
    // le banc annoncait « Pastilles : aucune » alors que le mecanisme etait branche.
    Transaction depassement;
    depassement.compte_id = id_compte;
    depassement.categorie_id = id_categories.at(id_categories.size() > 2 ? 2 : 0);
    depassement.type = TypeTransaction::depense;
    depassement.montant = 45000;
    depassement.date_operation = QDate::currentDate();
    depassement.description = QStringLiteral("Réparation imprévue");
    transactions->ajouter(depassement);
}

// Une attente en temps REEL : processEvents() seul rend la main des que la file est vide, donc
// un ressort anime n'a pas le temps de se poser. Indispensable pour mesurer le grossissement.
void attendre_ms(int duree)
{
    QElapsedTimer chrono;
    chrono.start();
    while (chrono.elapsed() < duree)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(4);
    }
}

void attendre()
{
    for (int i = 0; i < 5; ++i)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
    }
}

// Les blocs verticaux d'une page et leur hauteur : c'est ce qui dit OU passe la place, et
// donc ce que S8b doit reprendre. Une capture montre le symptome, ces nombres donnent la cause.
QString ligne_blocs(QWidget *page)
{
    QString texte;
    QLayout *disposition = page->layout();
    if (disposition == nullptr)
    {
        return QStringLiteral("pas de disposition");
    }
    for (int i = 0; i < disposition->count(); ++i)
    {
        QWidget *bloc = disposition->itemAt(i)->widget();
        if (bloc == nullptr || !bloc->isVisible())
        {
            continue;
        }
        const QString nom = bloc->objectName().isEmpty()
                                ? QString::fromLatin1(bloc->metaObject()->className())
                                : bloc->objectName();
        texte += QStringLiteral("%1%2 : %3 px")
                     .arg(texte.isEmpty() ? QString() : QStringLiteral(" | "))
                     .arg(nom)
                     .arg(bloc->height());
    }
    return texte.isEmpty() ? QStringLiteral("aucun bloc visible") : texte;
}

QString ligne_tableaux(QWidget *page)
{
    QString texte;
    const QList<QTableView *> tableaux = page->findChildren<QTableView *>();
    if (tableaux.isEmpty())
    {
        return QStringLiteral("aucun tableau");
    }
    for (QTableView *tableau : tableaux)
    {
        if (!tableau->isVisible())
        {
            continue;
        }
        const int viewport = tableau->viewport()->width();
        const int besoin = tableau->horizontalHeader()->length();
        const int defilement = tableau->horizontalScrollBar()->maximum();
        texte += QStringLiteral("tableau « %1 » : viewport %2 px, entetes %3 px, "
                                "defilement horizontal max %4")
                     .arg(tableau->objectName().isEmpty() ? QStringLiteral("sans nom")
                                                          : tableau->objectName())
                     .arg(viewport)
                     .arg(besoin)
                     .arg(defilement);
    }
    return texte.isEmpty() ? QStringLiteral("tableaux non visibles") : texte;
}
}  // namespace

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("IFRI-G16"));
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood-mesure"));
    application.setStyleSheet(Theme::feuille_de_style());

    const QString dossier = (argc > 1) ? QString::fromLocal8Bit(argv[1])
                                       : QStringLiteral("/tmp/captures_s8a");
    // Taille de fenetre demandee : 1100 x 720 par defaut (la maquette F3). Les deux arguments
    // facultatifs servent a mesurer la fenetre MINIMALE (960 x 600) sans recompiler : c'est la
    // question que pose S8c avant de decider s'il faut fusionner deux colonnes.
    const int largeur = (argc > 2) ? QString::fromLocal8Bit(argv[2]).toInt() : 1100;
    const int hauteur = (argc > 3) ? QString::fromLocal8Bit(argv[3]).toInt() : 720;
    QDir().mkpath(dossier);

    // Base neuve a chaque passage : aucune capture ne depend d'un reste de la veille.
    const QString chemin = dossier + QStringLiteral("/mesure.db");
    QFile::remove(chemin);

    GestionnaireBase base;
    const Resultat ouverture = base.ouvrir(chemin);
    DepotCompte depot_comptes(&base);
    DepotTransaction depot_transactions(&base);
    DepotCategorie depot_categories(&base);
    DepotBudget depot_budgets(&base);
    DepotParametre depot_parametres(&base);
    ServiceCompte service_comptes(&depot_comptes, &depot_transactions, &base);
    ServiceCategorie service_categories(&depot_categories, &depot_transactions, &base);
    ServiceTransaction service_transactions(&depot_transactions, &depot_comptes, &depot_categories);
    ServiceParametres service_parametres(&depot_parametres);
    // S9a : le depot des categories est transmis, comme dans main() : sans lui le banc
    // afficherait « 53 375 FCFA » a la place d'un nom de categorie, et la capture ne
    // prouverait pas ce que voit l'utilisateur.
    ServiceBudget service_budgets(&depot_budgets, &depot_transactions, &service_parametres, &base,
                                  &depot_categories);
    ServiceDonnees service_donnees(&base, &depot_comptes, &depot_transactions, &depot_budgets,
                                   &depot_categories);

    ContexteApplication contexte;
    contexte.chemin_base = chemin;
    contexte.base = &base;
    contexte.est_base_ouverte = ouverture.est_succes();
    contexte.message_ouverture = ouverture.est_succes() ? QString() : ouverture.message();
    contexte.version_schema = contexte.est_base_ouverte ? base.version_schema() : 0;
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

    remplir(&service_comptes, &service_categories, &service_transactions, &service_budgets);

    FenetrePrincipale fenetre(contexte);
    fenetre.resize(largeur, hauteur);
    fenetre.show();
    attendre();

    auto *pile = fenetre.findChild<QStackedWidget *>();
    // La barre du bas, si elle existe (elle n'existe pas sur develop : les deux passages
    // doivent produire le meme rapport, c'est ce qui rend l'ecart lisible).
    // Cherche par NOM D'OBJET, pas par classe : la barre est un QFrame sur la premiere
    // version de S8a et un QWidget depuis le dock. Le banc doit mesurer les deux.
    QWidget *barre = fenetre.findChild<QWidget *>(QStringLiteral("barreNavigation"));
    // Les entrees de navigation : boutons de la barre du bas apres le lot, boutons de la
    // barre laterale avant. On ne fabrique jamais la liste nous-memes : elle vient de l'ecran.
    QList<QAbstractButton *> destinations;
    if (barre != nullptr)
    {
        for (QToolButton *b : barre->findChildren<QToolButton *>())
        {
            // Le trait de separation porte lui aussi une zone (non cochable, sans libelle).
            // Il n'est pas une destination : mesure du 07/12, la barre en annoncait six
            // pour cinq pages, et le clic sur la sixieme tombait dans le vide.
            if (b->text().isEmpty())
            {
                continue;
            }
            destinations.append(b);
        }
    }
    else
    {
        for (QPushButton *b : fenetre.findChildren<QPushButton *>(QStringLiteral("boutonNavigation")))
        {
            destinations.append(b);
        }
    }
    QFrame *laterale = fenetre.findChild<QFrame *>(QStringLiteral("barreLaterale"));
    QWidget *dock = fenetre.findChild<QWidget *>(QStringLiteral("dockNavigation"));

    out() << "BANC DE MESURE M8-U (design I)  -  fenetre demandee " << largeur << " x " << hauteur
          << ", plateforme offscreen\n";
    out() << "Version : " << (barre != nullptr ? "APRES (barre du bas, S8a)"
                                               : "AVANT (barre laterale de 232 px)")
          << "\n";
    out() << "Base    : " << chemin << " (" << (ouverture.est_succes() ? "ouverte" : "ECHEC")
          << ")\n";
    out() << "Fenetre : " << fenetre.width() << " x " << fenetre.height() << " px\n";
    if (fenetre.centralWidget() != nullptr)
    {
        out() << "Zone centrale : largeur " << fenetre.centralWidget()->width() << " px\n";
    }
    if (pile != nullptr)
    {
        out() << "Pile de pages : largeur " << pile->width() << " px, hauteur "
              << pile->height() << " px, " << pile->count() << " page(s)\n";
    }
    out() << "Barre de navigation du bas : "
          << (barre != nullptr ? QStringLiteral("PRESENTE  -  %1 destination(s), hauteur %2 px")
                                     .arg(destinations.size())
                                     .arg(barre->height())
                               : QStringLiteral("ABSENTE"))
          << "\n";
    out() << "Barre laterale : "
          << (laterale != nullptr ? QStringLiteral("PRESENTE  -  largeur %1 px")
                                        .arg(laterale->width())
                                  : QStringLiteral("ABSENTE"))
          << "\n\n";

    // S9b : le dock porte SIX destinations, et la PREMIERE n'est plus la page 0. L'ordre des
    // entrees et l'ordre des pages ne coincident donc plus : le banc dit pour chacune quelle
    // page il attend, au lieu de supposer « entree i = page i » (le raccourci qui a masque le
    // probleme pendant deux lots).
    struct PageAttendue
    {
        int index;
        const char *nom;
    };
    const PageAttendue attendues[] = {
        { 5, "5_tableau_de_bord" }, { 0, "0_comptes" }, { 1, "1_transactions" },
        { 2, "2_budgets" },         { 3, "3_categories" }, { 4, "4_reglages" }
    };
    const int nombre_attendu = static_cast<int>(sizeof(attendues) / sizeof(attendues[0]));
    int echecs_navigation = 0;
    for (int i = 0; i < destinations.size() && i < nombre_attendu; ++i)
    {
        // On ouvre la page PAR LA NAVIGATION, jamais par un setCurrentIndex deguise : c'est
        // le critere de S8a (« les 5 pages sont ouvrables depuis la barre »).
        const QString moyen = (i < destinations.size())
                                  ? QStringLiteral("clic sur « %1 »")
                                        .arg(destinations.at(i)->text())
                                  : QStringLiteral("AUCUNE ENTREE");
        if (i < destinations.size())
        {
            destinations.at(i)->click();
        }
        attendre();

        QWidget *page = pile->currentWidget();
        const bool bonne_page = (pile->currentIndex() == attendues[i].index);
        if (!bonne_page)
        {
            ++echecs_navigation;
        }
        const QString capture = dossier + QStringLiteral("/page_")
                                + QString::fromLatin1(attendues[i].nom) + QStringLiteral(".png");
        fenetre.grab().save(capture);

        out() << "Page " << attendues[i].index << " (" << attendues[i].nom
              << ") : ouverte par " << moyen
              << " -> index de pile = " << pile->currentIndex()
              << (bonne_page ? " OK" : " ECHEC")
              << ", largeur page = " << (page != nullptr ? page->width() : -1) << " px\n";
        if (page != nullptr)
        {
            out() << "    page   : hauteur " << page->height() << " px | blocs : "
                  << ligne_blocs(page) << "\n";
            out() << "    " << ligne_tableaux(page) << "\n";
        // S9b : les trois chiffres du tableau de bord, lus A L'ECRAN (pas dans le service : ce
        // que le banc verifie, c'est ce que l'utilisateur voit).
        if (attendues[i].index == 5)
        {
            auto texte_de = [page](const char *nom) {
                QLabel *etiquette = page->findChild<QLabel *>(QString::fromLatin1(nom));
                return etiquette != nullptr ? etiquette->text() : QStringLiteral("(absent)");
            };
            QProgressBar *barre_globale =
                page->findChild<QProgressBar *>(QStringLiteral("progression_globale"));
            QListWidget *alertes =
                page->findChild<QListWidget *>(QStringLiteral("liste_alertes"));
            out() << "    chiffres du tableau de bord : total = « " << texte_de("total_depenses")
                  << " » | reste = « " << texte_de("reste_a_depenser") << " » | categorie = « "
                  << texte_de("categorie_dominante") << " »\n";
            out() << "    progression globale = " << (barre_globale ? barre_globale->value() : -1)
                  << " % | alertes affichees = " << (alertes ? alertes->count() : -1) << "\n";

            // BO-1 (S11a) : la preuve du risque R-2, lue A L'ECRAN. Avec Qt Charts le
            // tableau de bord porte un onglet « Graphiques » ; sans lui, il ne doit y avoir
            // NI onglet NI zone vide, mais une ligne qui explique l'absence. Le banc le dit,
            // et prend la capture de l'onglet quand il existe.
            QTabWidget *onglets =
                page->findChild<QTabWidget *>(QStringLiteral("onglets_tableau_de_bord"));
            QLabel *repli = page->findChild<QLabel *>(QStringLiteral("texte_sans_graphiques"));
            if (onglets != nullptr)
            {
                QStringList titres;
                for (int t = 0; t < onglets->count(); ++t)
                {
                    titres << onglets->tabText(t);
                }
                out() << "    graphiques : ONGLET PRESENT (" << onglets->count()
                      << " onglets : " << titres.join(QStringLiteral(", ")) << ")\n";
                onglets->setCurrentIndex(onglets->count() - 1);
                attendre();
                const QString capture_graphiques =
                    dossier + QStringLiteral("/page_5_tableau_de_bord_graphiques.png");
                fenetre.grab().save(capture_graphiques);
                out() << "    graphiques : camembert = "
                      << (page->findChild<QWidget *>(QStringLiteral("graphique_categories"))
                              != nullptr
                              ? "present"
                              : "absent")
                      << " | barres = "
                      << (page->findChild<QWidget *>(QStringLiteral("graphique_mois")) != nullptr
                              ? "presentes"
                              : "absentes")
                      << " | capture : " << capture_graphiques << "\n";
                onglets->setCurrentIndex(0);
                attendre();
            }
            else
            {
                out() << "    graphiques : PAS D'ONGLET (Qt Charts absent) -- ligne de repli "
                      << (repli != nullptr && repli->isVisible() ? "AFFICHEE" : "ABSENTE")
                      << " : « " << (repli != nullptr ? repli->text() : QStringLiteral("(absente)"))
                      << " »\n";
            }
        }
        }
        out() << "    capture : " << capture << "\n";
    }

    // --- Le grossissement : on pose le pointeur sur une destination et on lit les tailles.
    // Les pastilles : on demande au dock ce qu'il porte vraiment, element par element. Une
    // pastille posee a la main par le banc ne prouverait rien ; celle-ci vient des budgets.
    if (dock != nullptr)
    {
        QStringList lues;
        for (int i = 0; i < destinations.size(); ++i)
        {
            QString texte;
            const bool ok = QMetaObject::invokeMethod(dock, "pastille", Qt::DirectConnection,
                                                      Q_RETURN_ARG(QString, texte),
                                                      Q_ARG(int, i));
            if (ok && !texte.isEmpty())
            {
                lues << QStringLiteral("%1 = « %2 »").arg(destinations.at(i)->text(), texte);
            }
        }
        out() << "Pastilles      : "
              << (lues.isEmpty() ? QStringLiteral("aucune") : lues.join(QStringLiteral(", ")))
              << "\n\n";
    }

    if (dock != nullptr && destinations.size() >= 3) {
        QWidget *zone = destinations.at(2);
        QMouseEvent survol(QEvent::MouseMove, QPointF(zone->width() / 2.0, zone->height() / 2.0),
                           Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        // UNIQUEMENT le vrai geste : un QEvent::MouseMove envoye a la zone, comme le fait la
        // souris de l'utilisateur. Le 07/12 le banc appelait aussi `survoler()`, ce qui masquait
        // le fait que le dock ne recevait aucun evenement de ses tuiles (filtre installe a
        // l'envers). Mesurer par le raccourci, c'est ne rien mesurer.
        QCoreApplication::sendEvent(zone, &survol);
        attendre_ms(500);   // le ressort doit se poser : 500 ms, pas 5 tours de boucle
        QString tailles;
        for (int i = 0; i < destinations.size(); ++i) {
            double taille = 0.0;
            const bool lu = QMetaObject::invokeMethod(dock, "taille_element", Qt::DirectConnection,
                                                      Q_RETURN_ARG(double, taille), Q_ARG(int, i));
            tailles += QStringLiteral("%1%2").arg(i == 0 ? QString() : QStringLiteral(" / "))
                          .arg(lu ? QString::number(taille, 'f', 1) : QStringLiteral("?"));
        }
        out() << "\nSurvol de la destination 2  -  tailles des 5 elements (px) : " << tailles << "\n";
        fenetre.grab().save(dossier + QStringLiteral("/dock_survol.png"));
        out() << "    capture : " << dossier << "/dock_survol.png\n";
        // Depuis le 07/12 l'etiquette est PEINTE dans le dock : elle figure donc dans la
        // capture de la fenetre, et on lit son texte au composant.
        bool etiquette_vue = false;
        QString etiquette_lue;
        QMetaObject::invokeMethod(dock, "etiquette_visible", Qt::DirectConnection,
                                  Q_RETURN_ARG(bool, etiquette_vue));
        QMetaObject::invokeMethod(dock, "etiquette_texte", Qt::DirectConnection,
                                  Q_RETURN_ARG(QString, etiquette_lue));
        out() << "    etiquette : " << (etiquette_vue ? "PEINTE au-dessus de la tuile" : "ABSENTE")
              << " (« " << etiquette_lue << " ») -> " << dossier << "/dock_survol.png\n";
    }

    // L'etiquette apres un CLIC : la demande du 07/12 est qu'un clic montre le nom de la
    // destination aussi, pas seulement le survol (« on ne peut pas se fier juste a l'icone »).
    // Elle s'epingle 1,6 s puis s'efface : ici on verifie les deux moments, pointeur absent.
    if (dock != nullptr && !destinations.isEmpty())
    {
        QMetaObject::invokeMethod(dock, "survoler", Qt::DirectConnection, Q_ARG(int, -1));
        attendre_ms(300);
        destinations.at(destinations.size() - 1)->click();
        bool juste_apres = false;
        QMetaObject::invokeMethod(dock, "etiquette_visible", Qt::DirectConnection,
                                  Q_RETURN_ARG(bool, juste_apres));
        attendre_ms(2200);
        bool apres_delai = false;
        QMetaObject::invokeMethod(dock, "etiquette_visible", Qt::DirectConnection,
                                  Q_RETURN_ARG(bool, apres_delai));
        out() << "\nEtiquette apres un clic : visible tout de suite = "
              << (juste_apres ? "oui" : "NON") << " ; apres 2,2 s = "
              << (apres_delai ? "encore visible" : "effacee (attendu)") << "\n";
    }

    out() << "\nPages ouvertes par la navigation : " << (destinations.size() - echecs_navigation)
          << " / " << destinations.size() << " (echecs : " << echecs_navigation << ")\n";
    int marquee = -1;
    for (int i = 0; i < destinations.size(); ++i)
    {
        if (destinations.at(i)->isChecked())
        {
            marquee = i;
        }
    }
    out() << "Entree marquee apres le parcours : " << marquee
          << " (doit etre " << (destinations.size() - 1)
          << ", la derniere entree du dock, qui n'est plus la page 4)\n";
    out().flush();

    return (echecs_navigation == 0) ? 0 : 1;
}
