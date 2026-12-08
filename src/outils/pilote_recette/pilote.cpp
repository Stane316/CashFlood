// ---------------------------------------------------------------------------
// pilote.cpp — le pilote de la recette M8 (R-01 a R-26)
//
// Ce programme n'appartient PAS au depot. C'est l'instrument de mesure du passage
// technique : il assemble l'application exactement comme src/main.cpp (meme
// composition, meme contexte), il agit sur les VRAIS widgets par leur objectName,
// il lit ce que l'ecran affiche, et il enregistre les captures par QWidget::grab().
//
// Chaque ligne de la recette imprime PASS ou FAIL avec la valeur observee : le
// document signe reprend ces valeurs, il ne les invente pas.
// ---------------------------------------------------------------------------
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTimer>
#include <QtTest/QTest>

#include <cstdio>
#include <functional>
#include <memory>
#include <thread>

#include "core/contexte_application.h"
#include "core/donnees/depot_budget.h"
#include "core/donnees/depot_categorie.h"
#include "core/donnees/depot_compte.h"
#include "core/donnees/depot_parametre.h"
#include "core/donnees/depot_transaction.h"
#include "core/donnees/gestionnaire_base.h"
#include "core/modele/budget.h"
#include "core/modele/categorie.h"
#include "core/modele/compte.h"
#include "core/modele/filtre_transactions.h"
#include "core/modele/transaction.h"
#include "core/services/service_budget.h"
#include "core/services/service_categorie.h"
#include "core/services/service_compte.h"
#include "core/services/service_donnees.h"
#include "core/services/service_parametres.h"
#include "core/services/service_transaction.h"
#include "ui/delegues/delegue_pastille.h"
#include "ui/dialogues/dialogue_reinitialisation.h"
#include "ui/fenetre_principale.h"
#include "ui/theme.h"

// ---------------------------------------------------------------------------
// Le compte des verdicts
// ---------------------------------------------------------------------------
static int g_pass = 0;
static int g_fail = 0;

static void verdict(const QString &ref, bool ok, const QString &observe)
{
    if (ok)
    {
        ++g_pass;
    }
    else
    {
        ++g_fail;
    }
    printf("%s %s -- %s\n", ok ? "PASS" : "FAIL", ref.toUtf8().constData(),
           observe.toUtf8().constData());
    fflush(stdout);
}

// ---------------------------------------------------------------------------
// L'application assemblee, comme main.cpp la construit
// ---------------------------------------------------------------------------
class Application
{
public:
    explicit Application(const QString &chemin) : m_chemin(chemin)
    {
        m_base.reset(new GestionnaireBase);
        const Resultat ouverture = m_base->ouvrir(chemin);
        m_ouverte = ouverture.est_succes();
        m_message = ouverture.est_succes() ? QString() : ouverture.message();

        if (!m_ouverte)
        {
            m_contexte.chemin_base = chemin;
            m_contexte.base = m_base.data();
            m_contexte.est_base_ouverte = false;
            m_contexte.message_ouverture = m_message;
            m_contexte.version_schema = 0;
            m_fenetre.reset(new FenetrePrincipale(m_contexte));
            return;
        }

        m_depotComptes.reset(new DepotCompte(m_base.data()));
        m_depotTransactions.reset(new DepotTransaction(m_base.data()));
        m_depotCategories.reset(new DepotCategorie(m_base.data()));
        m_depotBudgets.reset(new DepotBudget(m_base.data()));
        m_depotParametres.reset(new DepotParametre(m_base.data()));

        m_comptes.reset(new ServiceCompte(m_depotComptes.data(), m_depotTransactions.data(),
                                          m_base.data()));
        m_categories.reset(new ServiceCategorie(m_depotCategories.data(),
                                                m_depotTransactions.data(), m_base.data()));
        m_transactions.reset(new ServiceTransaction(m_depotTransactions.data(),
                                                    m_depotComptes.data(),
                                                    m_depotCategories.data()));
        m_parametres.reset(new ServiceParametres(m_depotParametres.data()));
        m_budgets.reset(new ServiceBudget(m_depotBudgets.data(), m_depotTransactions.data(),
                                          m_parametres.data(), m_base.data(),
                                          m_depotCategories.data()));
        m_donnees.reset(new ServiceDonnees(m_base.data(), m_depotComptes.data(),
                                           m_depotTransactions.data(), m_depotBudgets.data(),
                                           m_depotCategories.data()));

        m_contexte.chemin_base = chemin;
        m_contexte.base = m_base.data();
        m_contexte.est_base_ouverte = true;
        m_contexte.version_schema = m_base->version_schema();
        m_contexte.depot_comptes = m_depotComptes.data();
        m_contexte.depot_transactions = m_depotTransactions.data();
        m_contexte.depot_categories = m_depotCategories.data();
        m_contexte.depot_budgets = m_depotBudgets.data();
        m_contexte.depot_parametres = m_depotParametres.data();
        m_contexte.comptes = m_comptes.data();
        m_contexte.categories = m_categories.data();
        m_contexte.transactions = m_transactions.data();
        m_contexte.budgets = m_budgets.data();
        m_contexte.donnees = m_donnees.data();
        m_contexte.parametres = m_parametres.data();

        m_fenetre.reset(new FenetrePrincipale(m_contexte));
    }

    void montrer()
    {
        m_fenetre->show();
        QTest::qWait(400);
    }

    void fermer()
    {
        if (m_fenetre)
        {
            m_fenetre->close();
            QTest::qWait(200);
        }
    }

    FenetrePrincipale *fenetre() { return m_fenetre.data(); }
    ContexteApplication &contexte() { return m_contexte; }
    bool est_ouverte() const { return m_ouverte; }
    QString message() const { return m_message; }
    QString chemin() const { return m_chemin; }
    ServiceCompte *comptes() { return m_comptes.data(); }
    ServiceCategorie *categories() { return m_categories.data(); }
    ServiceTransaction *transactions() { return m_transactions.data(); }
    ServiceBudget *budgets() { return m_budgets.data(); }
    ServiceParametres *parametres() { return m_parametres.data(); }
    ServiceDonnees *donnees() { return m_donnees.data(); }

private:
    QString m_chemin;
    bool m_ouverte = false;
    QString m_message;
    QScopedPointer<GestionnaireBase> m_base;
    QScopedPointer<DepotCompte> m_depotComptes;
    QScopedPointer<DepotTransaction> m_depotTransactions;
    QScopedPointer<DepotCategorie> m_depotCategories;
    QScopedPointer<DepotBudget> m_depotBudgets;
    QScopedPointer<DepotParametre> m_depotParametres;
    QScopedPointer<ServiceCompte> m_comptes;
    QScopedPointer<ServiceCategorie> m_categories;
    QScopedPointer<ServiceTransaction> m_transactions;
    QScopedPointer<ServiceParametres> m_parametres;
    QScopedPointer<ServiceBudget> m_budgets;
    QScopedPointer<ServiceDonnees> m_donnees;
    ContexteApplication m_contexte;
    QScopedPointer<FenetrePrincipale> m_fenetre;
};

// ---------------------------------------------------------------------------
// Les outils
// ---------------------------------------------------------------------------
static QString g_dossierCaptures = QStringLiteral("/tmp/recette/captures");
static QStringList g_dialoguesVus;

static void capturer(QWidget *w, const QString &nom)
{
    if (!w)
    {
        printf("   (capture %s impossible : widget absent)\n", nom.toUtf8().constData());
        return;
    }
    QDir().mkpath(g_dossierCaptures);
    const QString chemin = g_dossierCaptures + QLatin1Char('/') + nom;
    w->grab().save(chemin);
    printf("   capture : %s (%s)\n", nom.toUtf8().constData(),
           QFileInfo(chemin).exists() ? "ecrite" : "ECHEC");
    fflush(stdout);
}

static QWidget *page(FenetrePrincipale *f, const char *nom)
{
    return f->findChild<QWidget *>(QString::fromLatin1(nom));
}

static QPushButton *bouton(QWidget *racine, const char *nom)
{
    return racine ? racine->findChild<QPushButton *>(QString::fromLatin1(nom)) : nullptr;
}

static QLineEdit *champ(QWidget *racine, const char *nom)
{
    return racine ? racine->findChild<QLineEdit *>(QString::fromLatin1(nom)) : nullptr;
}

static QLabel *etiquette(QWidget *racine, const char *nom)
{
    return racine ? racine->findChild<QLabel *>(QString::fromLatin1(nom)) : nullptr;
}

static QComboBox *liste(QWidget *racine, const char *nom)
{
    return racine ? racine->findChild<QComboBox *>(QString::fromLatin1(nom)) : nullptr;
}

static QWidget *pile_page(FenetrePrincipale *f, int index)
{
    QStackedWidget *pile = f->findChild<QStackedWidget *>();
    return pile && index < pile->count() ? pile->widget(index) : nullptr;
}

static QAbstractButton *bouton_texte(FenetrePrincipale *f, const QString &texte)
{
    const QList<QAbstractButton *> tous = f->findChildren<QAbstractButton *>();
    for (QAbstractButton *b : tous)
    {
        if (b->text() == texte)
        {
            return b;
        }
    }
    return nullptr;
}

// Le nombre de lignes du tableau des operations (le proxy, donc ce qui est AFFICHE).
static int compter_lignes(QWidget *page)
{
    QTableView *vue = page ? page->findChild<QTableView *>(QStringLiteral("vue_transactions"))
                           : nullptr;
    if (vue == nullptr)
    {
        // Le nom d'objet n'est pas garanti : on prend la premiere vue de la page.
        vue = page ? page->findChild<QTableView *>() : nullptr;
    }
    return vue != nullptr && vue->model() != nullptr ? vue->model()->rowCount() : -1;
}

static QAction *action(FenetrePrincipale *f, const QString &texte)
{
    const QList<QAction *> actions = f->findChildren<QAction *>();
    for (QAction *a : actions)
    {
        if (a->text() == texte)
        {
            return a;
        }
    }
    return nullptr;
}

static QString barre_etat(FenetrePrincipale *f)
{
    const QList<QLabel *> etiquettes = f->statusBar()->findChildren<QLabel *>();
    for (QLabel *l : etiquettes)
    {
        if (l->text().contains(QStringLiteral("Base :")))
        {
            return l->text();
        }
    }
    return QString();
}

// Le titre de la page affichee. Les pages masquent leur propre etiquette_titre : le titre
// est celui de l'en-tete de la fenetre. On lit donc le texte REELLEMENT visible.
static QString titre_page(FenetrePrincipale *f)
{
    // « Tableau de bord » ajoute le 07/12 (BO-8, S9b) : c'est desormais le titre de l'ecran
    // d'accueil. Sans lui dans cette liste, R-03 rendait une chaine VIDE — le pilote ne
    // reconnaissait pas le titre et repondait « aucune page », ce qui ressemblait a un bug du
    // produit alors que c'etait la liste de l'instrument qui etait incomplete.
    const QStringList connus = {QStringLiteral("Mes comptes"), QStringLiteral("Transactions"),
                                QStringLiteral("Budgets"), QStringLiteral("Catégories"),
                                QStringLiteral("Réglages"), QStringLiteral("Tableau de bord")};
    for (QLabel *l : f->findChildren<QLabel *>())
    {
        if (l->isVisible() && connus.contains(l->text()))
        {
            return l->text();
        }
    }
    return QString();
}

// Un texte visible quelque part dans une page (etat vide, message, consequence...)
static QString texte_visible(QWidget *racine, const QString &fragment = QString())
{
    QStringList trouves;
    if (!racine)
    {
        return QString();
    }
    for (QLabel *l : racine->findChildren<QLabel *>())
    {
        if (l->isVisible() && !l->text().isEmpty()
            && (fragment.isEmpty() || l->text().contains(fragment)))
        {
            trouves << l->text();
        }
    }
    return trouves.join(QStringLiteral(" | "));
}

// Les boutons crees par le code n'ont pas d'objectName : on les reconnait a leur texte.
static QAbstractButton *bouton_page(QWidget *page, const QStringList &textes)
{
    if (!page)
    {
        return nullptr;
    }
    for (QAbstractButton *b : page->findChildren<QAbstractButton *>())
    {
        if (b->isVisible() && textes.contains(b->text()))
        {
            return b;
        }
    }
    for (QAbstractButton *b : page->findChildren<QAbstractButton *>())
    {
        if (textes.contains(b->text()))
        {
            return b;
        }
    }
    return nullptr;
}

static QPushButton *clic(QWidget *racine, const char *nom)
{
    QPushButton *b = bouton(racine, nom);
    if (!b)
    {
        printf("   !! bouton « %s » introuvable dans %s\n", nom,
               racine ? racine->objectName().toUtf8().constData() : "(page absente)");
        fflush(stdout);
        return nullptr;
    }
    b->click();
    return b;
}

static void clic_bouton(QAbstractButton *b, const char *quoi)
{
    if (!b)
    {
        printf("   !! bouton « %s » introuvable\n", quoi);
        fflush(stdout);
        return;
    }
    b->click();
}

static void aller_a(FenetrePrincipale *f, const QString &nom)
{
    QAbstractButton *b = bouton_texte(f, nom);
    if (b)
    {
        b->click();
        QTest::qWait(250);
    }
}

// ---------------------------------------------------------------------------
// L'intercepteur de dialogues modaux
// ---------------------------------------------------------------------------
static void fermer_boite(QWidget *d);

static void avec_dialogue(std::function<void()> declencheur,
                          std::function<void(QWidget *)> sur_dialogue)
{
    QTimer minuteur;
    minuteur.setInterval(50);
    QPointer<QWidget> dernier;
    int ticks = 0;
    QObject::connect(&minuteur, &QTimer::timeout, [&]() {
        QWidget *d = QApplication::activeModalWidget();
        if (d != dernier)
        {
            dernier = d;
            ticks = 0;
        }
        if (d && ticks == 0)
        {
            g_dialoguesVus << d->windowTitle();
            sur_dialogue(d);
        }
        if (d)
        {
            ++ticks;
            if (ticks > 120) // 6 s : le dialogue ne se ferme pas, on le ferme
            {
                printf("   !! dialogue « %s » reste ouvert : ferme de force\n",
                       d->windowTitle().toUtf8().constData());
                fflush(stdout);
                fermer_boite(d);
                ticks = 0;
            }
        }
    });
    minuteur.start();
    declencheur();
    QApplication::processEvents(QEventLoop::AllEvents, 100);
}

static void fermer_boite(QWidget *d)
{
    const QList<QPushButton *> boutons = d->findChildren<QPushButton *>();
    for (QPushButton *b : boutons)
    {
        if (b->text().contains(QStringLiteral("Compris"))
            || b->text().contains(QStringLiteral("OK")))
        {
            b->click();
            return;
        }
    }
    for (QPushButton *b : boutons)
    {
        if (b->text().contains(QStringLiteral("Annuler"))
            || b->text().contains(QStringLiteral("Fermer")))
        {
            b->click();
            return;
        }
    }
    if (QDialog *dialogue = qobject_cast<QDialog *>(d))
    {
        dialogue->reject();
    }
}

// Saisir une destination comme le ferait la main : le dossier dans le selecteur, le NOM dans
// le champ de saisie. `selectFile()` ne suffit pas : mesure du 07/12, il n'ecrase pas un nom
// deja propose (la sauvegarde partait sous le nom par defaut, et l'etape passait pour un echec
// alors que le fichier etait bien ecrit, ailleurs). On tape donc dans le champ.
static void saisir_destination(QFileDialog *fd, const QString &chemin)
{
    const QFileInfo cible(chemin);
    fd->setDirectory(cible.absolutePath());
    if (QLineEdit *champ = fd->findChild<QLineEdit *>(QStringLiteral("fileNameEdit")))
    {
        champ->setText(cible.fileName());
        champ->setFocus();
    }
    QTest::qWait(100);
}

static void valider_selecteur(QFileDialog *fd)
{
    // On clique le bouton du dialogue comme le ferait l'utilisateur ; « accept() » est
    // protege dans QFileDialog, et « done() » ne validerait pas le nom saisi.
    const QList<QAbstractButton *> boutons = fd->findChildren<QAbstractButton *>();
    for (QAbstractButton *b : boutons)
    {
        const QString texte = b->text();
        if (texte.contains(QStringLiteral("Save")) || texte.contains(QStringLiteral("Enregistrer")))
        {
            b->click();
            return;
        }
    }
    static_cast<QDialog *>(fd)->done(QDialog::Accepted);
}

static QString texte_boite(QWidget *d)
{
    QStringList morceaux;
    const QList<QLabel *> etiquettes = d->findChildren<QLabel *>();
    for (QLabel *l : etiquettes)
    {
        if (!l->text().isEmpty())
        {
            morceaux << l->text();
        }
    }
    return morceaux.join(QStringLiteral(" | "));
}

// Frappe caractere par caractere. Les caracteres ASCII passent par le clavier simule ; les
// autres (e, a, c cedille) sont inseres directement : QTest::keyClicks ne sait pas les
// traduire en touche sans table de clavier adaptee, et Qt interrompt le programme.
static void saisir(QLineEdit *c, const QString &texte)
{
    if (!c)
    {
        return;
    }
    c->clear();
    for (const QChar ch : texte)
    {
        if (ch.unicode() < 128)
        {
            QTest::keyClicks(c, QString(ch));
        }
        else
        {
            c->insert(QString(ch));
        }
        QTest::qWait(15);
    }
    QTest::qWait(100);
}

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("IFRI-G16"));
    QCoreApplication::setApplicationName(QStringLiteral("Cashflood"));
    application.setStyleSheet(Theme::feuille_de_style());

    const QString dossier = QStringLiteral("/tmp/recette/donnees");
    QDir().mkpath(dossier);
    const QString chemin = dossier + QStringLiteral("/cashflood.db");
    QFile::remove(chemin);
    QFile::remove(QStringLiteral("/tmp/recette/sauvegarde.db"));
    QFile::remove(QStringLiteral("/tmp/recette/reset_sauvegarde.db"));
    // Les sorties des etapes qui precedent : un reliquat d'un passage precedent fait apparaitre
    // la confirmation « le fichier existe deja », que le pilote ne sait pas rendre.
    const QDir dossierRecette(QStringLiteral("/tmp/recette"));
    const QStringList reliquats = dossierRecette.entryList(
        {QStringLiteral("*.csv"), QStringLiteral("parcours.db")}, QDir::Files);
    for (const QString &nom : reliquats)
    {
        QFile::remove(dossierRecette.filePath(nom));
    }

    // Chien de garde global : si le parcours se bloque, on le dit et on sort (3).
    std::thread garde([]() {
        std::this_thread::sleep_for(std::chrono::seconds(150));
        printf("\n!! DELAI GLOBAL DEPASSE : le parcours est bloque\n");
        fflush(stdout);
        std::_Exit(3);
    });
    garde.detach();

    std::unique_ptr<Application> app(new Application(chemin));
    app->montrer();
    FenetrePrincipale *f = app->fenetre();

    if (qEnvironmentVariableIsSet("PILOTE_DEBUG"))
    {
        printf("--- diagnostic ---\n");
        for (QWidget *w : f->findChildren<QWidget *>())
        {
            const QString n = w->objectName();
            if (n.startsWith(QStringLiteral("Page")))
            {
                printf("page : %s  visible=%d\n", n.toUtf8().constData(), w->isVisible() ? 1 : 0);
            }
        }
        for (QLabel *l : f->findChildren<QLabel *>())
        {
            const QString n = l->objectName();
            if (n == QStringLiteral("etiquette_titre") || n == QStringLiteral("etiquette_liste_vide"))
            {
                printf("label %s = « %s » visible=%d\n", n.toUtf8().constData(),
                       l->text().toUtf8().constData(), l->isVisible() ? 1 : 0);
            }
        }
        for (QAbstractButton *b : f->findChildren<QAbstractButton *>())
        {
            if (!b->text().isEmpty())
            {
                printf("bouton « %s » visible=%d actif=%d\n", b->text().toUtf8().constData(),
                       b->isVisible() ? 1 : 0, b->isEnabled() ? 1 : 0);
            }
        }
        for (QAction *a : f->findChildren<QAction *>())
        {
            printf("action « %s »\n", a->text().toUtf8().constData());
        }
        return 0;
    }

    // =====================================================================
    // BLOC 1 — lancement et navigation (R-01 a R-08)
    // =====================================================================

    // --- R-01
    {
        const QString etat = barre_etat(f);
        const bool ok = app->est_ouverte() && QFileInfo::exists(chemin)
                        && etat.contains(QStringLiteral("schéma v"))
                        && etat.contains(QStringLiteral("0 compte"));
        verdict("R-01", ok,
                QStringLiteral("base ouverte = %1 ; fichier = %2 ; barre d'etat = « %3 »")
                    .arg(app->est_ouverte() ? "oui" : "non")
                    .arg(QFileInfo::exists(chemin) ? "present" : "ABSENT")
                    .arg(etat));
    }

    // --- R-02
    {
        QStringList menus;
        for (QAction *a : f->menuBar()->actions())
        {
            menus << a->text().remove(QLatin1Char('&'));
        }
        QStringList entrees;
        for (const QString &nom : {QStringLiteral("Comptes"), QStringLiteral("Transactions"),
                                   QStringLiteral("Budgets"), QStringLiteral("Catégories"),
                                   QStringLiteral("Réglages")})
        {
            if (bouton_texte(f, nom))
            {
                entrees << nom;
            }
        }
        const bool ok = f->windowTitle() == QStringLiteral("Ca$hfl00d — gestion de budget")
                        && menus.size() == 3 && menus.at(0) == QStringLiteral("Fichier")
                        && menus.at(1) == QStringLiteral("Édition")
                        && menus.at(2) == QStringLiteral("Aide") && entrees.size() == 5;
        verdict("R-02", ok,
                QStringLiteral("titre = « %1 » ; menus = %2 ; entrees = %3")
                    .arg(f->windowTitle(), menus.join(QStringLiteral(", ")),
                         entrees.join(QStringLiteral(" / "))));
        capturer(f, QStringLiteral("01_lancement.png"));

        // la capture du menu demandee par la fiche M8 (4.3) : on ouvre « Fichier »
        const QList<QAction *> actionsMenu = f->menuBar()->actions();
        if (!actionsMenu.isEmpty() && actionsMenu.first()->menu())
        {
            QMenu *fichier = actionsMenu.first()->menu();
            fichier->popup(f->mapToGlobal(QPoint(8, 24)));
            QTest::qWait(400);
            capturer(fichier, QStringLiteral("09_menu_fichier.png"));
            fichier->close();
            QTest::qWait(150);
        }
    }

    // --- R-03
    {
        // CHANGE LE 07/12/2026 (BO-8, S9b) : le produit ne s'ouvre plus sur « Mes comptes » mais
        // sur le tableau de bord — c'est une demande explicite de la fiche BO-8 (« ouvert au
        // lancement »), pas un effet de bord. Le critere de R-03 devient donc : l'ecran
        // d'accueil est le tableau de bord, ET les cinq pages restent atteignables (R-04).
        const QString titre = titre_page(f);
        const bool ok = titre == QStringLiteral("Tableau de bord");
        verdict("R-03", ok,
                QStringLiteral("page affichee au lancement = « %1 » (attendu : « Tableau de "
                               "bord » depuis BO-8)").arg(titre));
    }

    // --- R-04
    {
        QStringList vues;
        for (const QString &nom : {QStringLiteral("Transactions"), QStringLiteral("Budgets"),
                                   QStringLiteral("Catégories"), QStringLiteral("Réglages"),
                                   QStringLiteral("Comptes")})
        {
            aller_a(f, nom);
            vues << titre_page(f);
        }
        const QString videComptes = texte_visible(page(f, "PageComptes"), QStringLiteral("Aucun compte"));
        const bool etat_vide = !videComptes.isEmpty();

        QWidget *pt = pile_page(f, 1);
        QString texte;
        avec_dialogue(
            [&]() {
                aller_a(f, QStringLiteral("Transactions"));
                clic_bouton(bouton_page(pt, {QStringLiteral("Ajouter une opération"),
                                             QStringLiteral("Ajouter")}),
                            "Ajouter une opération");
            },
            [&](QWidget *d) {
                texte = texte_boite(d);
                capturer(d, QStringLiteral("annexe_refus_sans_compte.png"));
                fermer_boite(d);
            });
        const bool ok = etat_vide && vues.size() == 5
                        && texte.contains(QStringLiteral("Créez d'abord un compte"));
        verdict("R-04", ok,
                QStringLiteral("5 pages visitees (%1) ; etat vide « Aucun compte » = %2 ; refus de saisie = « %3 »")
                    .arg(vues.join(QStringLiteral(" / ")), etat_vide ? "oui" : "non", texte));
    }

    // --- R-05
    {
        QString titre;
        QString texte;
        aller_a(f, QStringLiteral("Comptes"));
        avec_dialogue(
            [&]() {
                QAbstractButton *creation = bouton_texte(f, QStringLiteral("+ Créer un compte"));
                if (!creation)
                {
                    creation = bouton_texte(f, QStringLiteral("Créer un compte"));
                }
                if (creation)
                {
                    creation->click();
                }
            },
            [&](QWidget *d) {
                titre = d->windowTitle();
                texte = texte_boite(d);
                capturer(d, QStringLiteral("annexe_dialogue_compte.png"));
                if (QDialog *dialogue = qobject_cast<QDialog *>(d))
                {
                    dialogue->reject();
                }
            });
        const bool ok = titre == QStringLiteral("Nouveau compte")
                        && titre_page(f) == QStringLiteral("Mes comptes");
        verdict("R-05", ok,
                QStringLiteral("dialogue « %1 » ouvert depuis le bouton de l'etat vide ; page = « %2 » ; erreur montree d'emblee = %3")
                    .arg(titre, titre_page(f),
                         texte.contains(QStringLiteral("obligatoire")) ? "oui" : "non"));
    }

    // --- R-06
    {
        QWidget *pc = page(f, "PageComptes");
        avec_dialogue(
            [&]() { clic(pc, "bouton_ajouter"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_nom"), QStringLiteral("Compte courant"));
                saisir(champ(d, "champ_solde_initial"), QStringLiteral("10000"));
                capturer(d, QStringLiteral("annexe_dialogue_compte_rempli.png"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(400);
        QListWidget *listeComptes = pc->findChild<QListWidget *>(QStringLiteral("liste_comptes"));
        const QString etat = barre_etat(f);
        // « le compte est propose dans la liste des comptes » : on l'ouvre pour le lire
        aller_a(f, QStringLiteral("Transactions"));
        QStringList proposes;
        QWidget *ptx = pile_page(f, 1);
        avec_dialogue(
            [&]() {
                clic_bouton(bouton_page(ptx, {QStringLiteral("Ajouter une opération"),
                                              QStringLiteral("Ajouter")}),
                            "Ajouter une opération");
            },
            [&](QWidget *d) {
                QComboBox *combo = liste(d, "liste_deroulante_compte");
                if (combo)
                {
                    for (int i = 0; i < combo->count(); ++i)
                    {
                        proposes << combo->itemText(i);
                    }
                }
                if (QDialog *dialogue = qobject_cast<QDialog *>(d))
                {
                    dialogue->reject();
                }
            });
        aller_a(f, QStringLiteral("Comptes"));
        const bool ok = listeComptes && listeComptes->count() == 1
                        && etat.contains(QStringLiteral("1 compte"))
                        && proposes.contains(QStringLiteral("Compte courant"));
        verdict("R-06", ok,
                QStringLiteral("compte cree : liste = %1 ligne(s) ; barre d'etat = « %2 » ; propose dans Transactions = %3")
                    .arg(listeComptes ? listeComptes->count() : -1)
                    .arg(etat, proposes.join(QStringLiteral(", "))));
    }

    // --- R-07
    {
        QWidget *pc = page(f, "PageComptes");
        QListWidget *listeComptes = pc->findChild<QListWidget *>(QStringLiteral("liste_comptes"));
        listeComptes->setCurrentRow(0);
        QTest::qWait(150);
        QString consigne;
        avec_dialogue(
            [&]() { clic(pc, "bouton_supprimer"); },
            [&](QWidget *d) {
                consigne = texte_boite(d);
                saisir(champ(d, "champ_nom_confirmation"), QStringLiteral("Compte courant"));
                capturer(d, QStringLiteral("annexe_suppression_compte.png"));
                bouton(d, "bouton_supprimer")->click();
            });
        QTest::qWait(500);
        const QString vide = texte_visible(pc, QStringLiteral("Aucun compte"));
        const QString etat = barre_etat(f);
        const bool ok = !vide.isEmpty() && etat.contains(QStringLiteral("0 compte"));
        verdict("R-07", ok,
                QStringLiteral("etat vide = « %1 » ; barre d'etat = « %2 » ; confirmation demandee = %3")
                    .arg(vide, etat,
                         consigne.contains(QStringLiteral("Tapez le nom")) ? "oui" : "non"));
        capturer(f, QStringLiteral("02_comptes_vide.png"));
    }

    // --- R-08
    {
        QWidget *pc = page(f, "PageComptes");
        avec_dialogue(
            [&]() { clic(pc, "bouton_ajouter"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_nom"), QStringLiteral("Courant"));
                saisir(champ(d, "champ_solde_initial"), QStringLiteral("10000"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(400);

        QWidget *pt = pile_page(f, 1);
        avec_dialogue(
            [&]() {
                aller_a(f, QStringLiteral("Transactions"));
                clic_bouton(bouton_page(pt, {QStringLiteral("Ajouter une opération"),
                                             QStringLiteral("Ajouter")}),
                            "Ajouter une opération");
            },
            [&](QWidget *d) {
                saisir(champ(d, "champ_montant"), QStringLiteral("1500"));
                saisir(champ(d, "champ_description"), QStringLiteral("Marché test"));
                capturer(d, QStringLiteral("annexe_dialogue_transaction.png"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(400);
        const int avant = app->transactions()->rechercher(FiltreTransactions()).size();

        // la relance : on ferme, on detruit l'assemblage, on reassemble sur le meme fichier
        app->fermer();
        app.reset(new Application(chemin));
        app->montrer();
        f = app->fenetre();
        QListWidget *liste2 = page(f, "PageComptes")
                                  ->findChild<QListWidget *>(QStringLiteral("liste_comptes"));
        const QString etat = barre_etat(f);
        const bool ok = avant == 1 && liste2 && liste2->count() == 1
                        && etat.contains(QStringLiteral("1 compte"))
                        && app->contexte().chemin_base == chemin;
        verdict("R-08", ok,
                QStringLiteral("1 operation avant la relance ; apres relance : %1 compte(s), barre d'etat = « %2 », chemin = %3")
                    .arg(liste2 ? liste2->count() : -1)
                    .arg(etat, app->contexte().chemin_base));
        capturer(f, QStringLiteral("annexe_apres_relance.png"));
    }

    // =====================================================================
    // BLOC 2 — sauvegarde (R-09)
    // =====================================================================
    {
        const QString destination = QStringLiteral("/tmp/recette/sauvegarde.db");
        QStringList titres;
        QAction *sauvegarder = action(f, QStringLiteral("&Sauvegarder la base…"));
        avec_dialogue(
            [&]() { sauvegarder->trigger(); },
            [&](QWidget *d) {
                titres << d->windowTitle();
                if (QFileDialog *fd = qobject_cast<QFileDialog *>(d))
                {
                    saisir_destination(fd, destination);
                    valider_selecteur(fd);
                }
                else
                {
                    capturer(d, QStringLiteral("annexe_sauvegarde_faite.png"));
                    fermer_boite(d);
                }
            });
        QTest::qWait(300);
        const bool fichier = QFileInfo::exists(destination);

        // l'annulation : rien ne se passe, aucun message
        titres.clear();
        avec_dialogue(
            [&]() { sauvegarder->trigger(); },
            [&](QWidget *d) {
                titres << d->windowTitle();
                if (QFileDialog *fd = qobject_cast<QFileDialog *>(d))
                {
                    fd->reject();
                }
                else
                {
                    fermer_boite(d);
                }
            });
        QTest::qWait(200);
        const bool ok = fichier && titres.size() == 1; // seul le selecteur a paru
        verdict("R-09", ok,
                QStringLiteral("sauvegarde ecrite = %1 ; dialogue(s) apres annulation = %2")
                    .arg(fichier ? "oui" : "NON", titres.join(QStringLiteral(", "))));
    }

    // =====================================================================
    // BLOC 3 — propagation (R-10 a R-14)
    // =====================================================================
    // --- R-10 : renommer le compte, sans redemarrer
    {
        QWidget *pc = page(f, "PageComptes");
        QListWidget *listeComptes = pc->findChild<QListWidget *>(QStringLiteral("liste_comptes"));
        listeComptes->setCurrentRow(0);
        QTest::qWait(250);
        QString titreDialogue;
        avec_dialogue(
            [&]() { clic(pc, "bouton_modifier"); },
            [&](QWidget *d) {
                titreDialogue = d->windowTitle();
                saisir(champ(d, "champ_nom"), QStringLiteral("Courant renommé"));
                clic(d, "bouton_valider");
            });
        QTest::qWait(500);
        printf("   R-10 : dialogue de modification = « %s »\n",
               titreDialogue.toUtf8().constData());
        fflush(stdout);

        QStringList vus;
        QWidget *ptx = pile_page(f, 1);
        aller_a(f, QStringLiteral("Transactions"));
        QComboBox *comboTx = liste(ptx, "liste_deroulante_compte");
        if (comboTx)
        {
            QStringList contenu;
            for (int i = 0; i < comboTx->count(); ++i)
            {
                contenu << comboTx->itemText(i);
            }
            printf("   R-10 : filtre des comptes = [%s]\n", contenu.join(QStringLiteral(" ; ")).toUtf8().constData());
            fflush(stdout);
            for (int i = 0; i < comboTx->count(); ++i)
            {
                if (comboTx->itemText(i).contains(QStringLiteral("renommé")))
                {
                    vus << QStringLiteral("filtre des comptes");
                }
            }
        }
        QTableView *vue = ptx ? ptx->findChild<QTableView *>() : nullptr;
        if (vue && vue->model() && vue->model()->rowCount() > 0)
        {
            const QString compte = vue->model()->index(0, 3).data().toString();
            if (compte.contains(QStringLiteral("renommé")))
            {
                vus << QStringLiteral("colonne Compte du tableau");
            }
            else
            {
                printf("   R-10 : colonne Compte = « %s »\n", compte.toUtf8().constData());
                fflush(stdout);
            }
        }
        capturer(f, QStringLiteral("03_transactions.png"));
        const bool ok = vus.size() >= 2;
        verdict("R-10", ok,
                QStringLiteral("nouveau nom visible sans redemarrage dans : %1")
                    .arg(vus.isEmpty() ? QStringLiteral("RIEN") : vus.join(QStringLiteral(" + "))));
    }

    // --- R-11 : renommer une categorie
    {
        aller_a(f, QStringLiteral("Catégories"));
        QWidget *pcat = page(f, "PageCategories");
        QTableView *tableau = pcat->findChild<QTableView *>(QStringLiteral("tableau_categories"));
        printf("   R-11 : tableau des categories = %d ligne(s), %d colonne(s)\n",
               tableau && tableau->model() ? tableau->model()->rowCount() : -1, tableau && tableau->model() ? tableau->model()->columnCount() : -1);
        fflush(stdout);
        int ligne = 0;
        for (int i = 0; tableau->model() && i < tableau->model()->rowCount(); ++i)
        {
            if (tableau->model() && tableau->model()->index(i, 1).data().toString()
                                             == QStringLiteral("Personnalisée"))
            {
                ligne = i;
                break;
            }
        }
        tableau->selectRow(ligne);
        QTest::qWait(200);
        capturer(f, QStringLiteral("05_categories.png"));
        QString ancien = tableau->model() ? tableau->model()->index(ligne, 0).data().toString()
                                          : QStringLiteral("(aucune)");
        avec_dialogue(
            [&]() { clic(pcat, "bouton_renommer"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_nom"), QStringLiteral("Alimentation maison"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(400);
        aller_a(f, QStringLiteral("Transactions"));
        QComboBox *comboCat = liste(pile_page(f, 1), "liste_deroulante_categorie");
        bool trouve = false;
        if (comboCat)
        {
            QStringList contenu;
            for (int i = 0; i < comboCat->count(); ++i)
            {
                contenu << comboCat->itemText(i);
            }
            printf("   R-11 : filtre des categories = [%s]\n", contenu.join(QStringLiteral(" ; ")).toUtf8().constData());
            fflush(stdout);
            for (int i = 0; i < comboCat->count(); ++i)
            {
                if (comboCat->itemText(i) == QStringLiteral("Alimentation maison"))
                {
                    trouve = true;
                }
            }
        }
        verdict("R-11", trouve,
                QStringLiteral("« %1 » renommee en « Alimentation maison » ; visible dans le filtre des transactions = %2")
                    .arg(ancien, trouve ? "oui" : "NON"));
    }

    // --- R-12 : supprimer un compte qui a des operations
    {
        aller_a(f, QStringLiteral("Comptes"));
        QWidget *pc = page(f, "PageComptes");
        QListWidget *listeComptes = pc->findChild<QListWidget *>(QStringLiteral("liste_comptes"));
        listeComptes->setCurrentRow(0);
        QTest::qWait(150);
        QString consequence;
        avec_dialogue(
            [&]() { clic(pc, "bouton_supprimer"); },
            [&](QWidget *d) {
                consequence = texte_boite(d);
                saisir(champ(d, "champ_nom_confirmation"), QStringLiteral("Courant renommé"));
                bouton(d, "bouton_supprimer")->click();
            });
        QTest::qWait(500);
        const int restantes = app->transactions()->rechercher(FiltreTransactions()).size();
        const QString etat = barre_etat(f);
        const bool annonce = consequence.contains(QStringLiteral("transaction"));
        const bool ok = annonce && restantes == 0 && etat.contains(QStringLiteral("0 compte"));
        verdict("R-12", ok,
                QStringLiteral("le dialogue annonce les operations = %1 (« %2 ») ; apres suppression : %3 operation(s), barre d'etat = « %4 »")
                    .arg(annonce ? "oui" : "NON", consequence)
                    .arg(restantes)
                    .arg(etat));
    }

    // --- preparation de R-13 et R-14 (l'etat de depart, pas le geste teste)
    {
        app->comptes()->creer(QStringLiteral("Courant"), 50000);
        app->comptes()->creer(QStringLiteral("Épargne"), 200000);
        app->categories()->creer(QStringLiteral("Restaurant"));
        const int compte = app->comptes()->lister().first().id;
        int resto = 0;
        for (const Categorie &c : app->categories()->lister())
        {
            if (c.nom == QStringLiteral("Restaurant"))
            {
                resto = c.id;
            }
        }
        Transaction t;
        t.compte_id = compte;
        t.categorie_id = resto;
        t.type = TypeTransaction::depense;
        t.montant = 7500;
        t.date_operation = QDate::currentDate();
        t.description = QStringLiteral("Déjeuner");
        app->transactions()->ajouter(t);
        app->budgets()->creer(QStringLiteral("Vie courante"), 100000,
                              {app->categories()->divers().id});
        QTest::qWait(300);
        aller_a(f, QStringLiteral("Comptes"));
        aller_a(f, QStringLiteral("Catégories"));
    }

    // --- R-13 : supprimer une categorie utilisee
    {
        QWidget *pcat = page(f, "PageCategories");
        QTableView *tableau = pcat->findChild<QTableView *>(QStringLiteral("tableau_categories"));
        int ligne = -1;
        for (int i = 0; tableau->model() && i < tableau->model()->rowCount(); ++i)
        {
            if (tableau->model() && tableau->model()->index(i, 0).data().toString()
                                           == QStringLiteral("Restaurant"))
            {
                ligne = i;
            }
        }
        if (ligne >= 0)
        {
            tableau->selectRow(ligne);
            QTest::qWait(200);
        }
        QString consequence;
        avec_dialogue(
            [&]() { clic(pcat, "bouton_supprimer"); },
            [&](QWidget *d) {
                consequence = texte_boite(d);
                capturer(d, QStringLiteral("annexe_suppression_categorie.png"));
                bouton(d, "bouton_supprimer")->click();
            });
        QTest::qWait(500);
        bool encore = false;
        for (const Categorie &c : app->categories()->lister())
        {
            if (c.nom == QStringLiteral("Restaurant"))
            {
                encore = true;
            }
        }
        int restantes = app->transactions()->rechercher(FiltreTransactions()).size();
        // la categorie disparait, les operations sont reclassees dans « Divers »
        const bool ok = !encore && restantes == 1;
        verdict("R-13", ok,
                QStringLiteral("categorie « Restaurant » encore presente = %1 ; operations conservees = %2 ; dialogue = « %3 »")
                    .arg(encore ? "OUI" : "non")
                    .arg(restantes)
                    .arg(consequence));
    }

    // --- R-14 : le jour de debut de periode, et son effet sur les budgets
    {
        aller_a(f, QStringLiteral("Budgets"));
        QWidget *pb = page(f, "PageBudgets");
        const QString avant = etiquette(pb, "etiquette_periode") ? etiquette(pb, "etiquette_periode")->text() : QString();

        aller_a(f, QStringLiteral("Réglages"));
        QWidget *pr = page(f, "PageReglages");
        QSpinBox *jour = pr->findChild<QSpinBox *>(QStringLiteral("compteur_jour"));
        if (jour)
        {
            jour->setValue(15);
            QTest::qWait(150);
        }
        clic(pr, "bouton_enregistrer");
        QTest::qWait(600);
        capturer(f, QStringLiteral("06_reglages.png"));

        aller_a(f, QStringLiteral("Budgets"));
        const QString apres = etiquette(pb, "etiquette_periode") ? etiquette(pb, "etiquette_periode")->text() : QString();
        capturer(f, QStringLiteral("04_budgets.png"));
        const bool ok = apres.contains(QStringLiteral("15")) && apres != avant;
        verdict("R-14", ok,
                QStringLiteral("periode avant = « %1 » ; apres le 15 = « %2 » ; reglage enregistre = %3")
                    .arg(avant, apres,
                         app->parametres()->jour_debut_mois() == 15 ? "oui" : "non"));
    }

    // =====================================================================
    // BLOC 4 — reinitialisation (R-15 a R-21)
    // =====================================================================
    // --- preparation de R-16 : 2 comptes, 3 categories, 5 operations, 2 budgets
    {
        app->categories()->creer(QStringLiteral("Cadeaux"));
        app->categories()->creer(QStringLiteral("Santé perso"));
        app->categories()->creer(QStringLiteral("Transport perso"));
        const QList<Compte> comptes = app->comptes()->lister();
        QList<int> cats;
        for (const Categorie &c : app->categories()->lister())
        {
            if (!c.est_systeme)
            {
                cats << c.id;
            }
        }
        for (int i = 0; i < 4; ++i)
        {
            Transaction t;
            t.compte_id = comptes.at(i % comptes.size()).id;
            t.categorie_id = cats.at(i % cats.size());
            t.type = (i % 2 == 0) ? TypeTransaction::depense : TypeTransaction::revenu;
            t.montant = 1000 * (i + 1);
            t.date_operation = QDate::currentDate();
            t.description = QStringLiteral("Preparation %1").arg(i + 1);
            app->transactions()->ajouter(t);
        }
        app->budgets()->creer(QStringLiteral("Loisirs"), 20000, {cats.first()});
        // le filtre de R-17 : une categorie personnelle selectionnee
        aller_a(f, QStringLiteral("Transactions"));
        QComboBox *filtre = liste(pile_page(f, 1), "liste_deroulante_categorie");
        if (filtre && filtre->count() > 1)
        {
            filtre->setCurrentIndex(1);
            QTest::qWait(300);
        }
        {
            QComboBox *c1 = liste(pile_page(f, 1), "liste_deroulante_compte");
            QStringList contenu;
            for (int i = 0; c1 && i < c1->count(); ++i)
            {
                contenu << c1->itemText(i);
            }
            printf("   filtre des comptes apres la preparation = [%s]\n",
                   contenu.join(QStringLiteral(" ; ")).toUtf8().constData());
            fflush(stdout);
        }
        printf("   preparation : %d compte(s), %d operation(s), %d budget(s), filtre categorie = index %d\n",
               app->comptes()->lister().size(),
               app->transactions()->rechercher(FiltreTransactions()).size(),
               app->budgets()->lister().size(), filtre ? filtre->currentIndex() : -1);
        fflush(stdout);
    }

    // --- R-15 : reinitialiser puis annuler
    {
        const int comptes_avant = app->comptes()->lister().size();
        const int operations_avant = app->transactions()->rechercher(FiltreTransactions()).size();
        QAction *reinit = action(f, QStringLiteral("&Réinitialiser les données…"));
        avec_dialogue(
            [&]() { reinit->trigger(); },
            [&](QWidget *d) {
                capturer(d, QStringLiteral("annexe_reinit_ouverture.png"));
                bouton(d, "bouton_annuler")->click();
            });
        QTest::qWait(400);
        const bool ok = app->comptes()->lister().size() == comptes_avant
                        && app->transactions()->rechercher(FiltreTransactions()).size() == operations_avant;
        verdict("R-15", ok,
                QStringLiteral("apres Annuler : %1 compte(s) (avant %2), %3 operation(s) (avant %4)")
                    .arg(app->comptes()->lister().size())
                    .arg(comptes_avant)
                    .arg(app->transactions()->rechercher(FiltreTransactions()).size())
                    .arg(operations_avant));
    }

    // --- R-16 : reinitialiser AVEC sauvegarde
    {
        const QString destination = QStringLiteral("/tmp/recette/reset_sauvegarde.db");
        QAction *reinit = action(f, QStringLiteral("&Réinitialiser les données…"));
        bool actif_avant_mot = true;
        bool actif_apres_mot = false;
        bool captureDejaFaite = false;
        QString titre;
        avec_dialogue(
            [&]() { reinit->trigger(); },
            [&](QWidget *d) {
                titre = d->windowTitle();
                printf("   R-16 : dialogue vu = « %s » (%s)\n",
                       titre.toUtf8().constData(), d->metaObject()->className());
                fflush(stdout);
                if (QFileDialog *fd = qobject_cast<QFileDialog *>(d))
                {
                    fd->selectFile(destination);
                    QTest::qWait(120);
                    valider_selecteur(fd);
                    return;
                }
                if (!champ(d, "champ_confirmation"))
                {
                    capturer(d, QStringLiteral("annexe_boite_reinitialisation.png"));
                    fermer_boite(d);
                    return;
                }
                QCheckBox *coche = d->findChild<QCheckBox *>(QStringLiteral("case_sauvegarde"));
                QLineEdit *mot = champ(d, "champ_confirmation");
                QPushButton *effacer = bouton(d, "bouton_effacer");
                if (coche && !coche->isChecked())
                {
                    coche->setChecked(true);
                    QTest::qWait(200);
                }
                // La destination ne peut venir que de « Parcourir… » : le champ est en lecture
                // seule et le dialogue garde sa propre copie du chemin. On appelle donc la
                // methode publique que le bouton utilise (definir_destination) : le selecteur
                // de fichiers, lui, ne se signale pas comme dialogue modal au harnais.
                if (DialogueReinitialisation *dr = qobject_cast<DialogueReinitialisation *>(d))
                {
                    if (champ(d, "champ_destination")->text().isEmpty())
                    {
                        dr->definir_destination(destination);
                        QTest::qWait(250);
                    }
                }
                actif_avant_mot = effacer->isEnabled();
                saisir(mot, QStringLiteral("EFFACER"));
                QTest::qWait(300);
                actif_apres_mot = effacer->isEnabled();
                if (actif_apres_mot && !captureDejaFaite)
                {
                    captureDejaFaite = true;
                    capturer(d, QStringLiteral("07_reinitialisation.png"));
                }
                if (actif_apres_mot)
                {
                    effacer->click();
                }
                else
                {
                    printf("   !! bouton Effacer reste inactif (destination = « %s »)\n",
                           champ(d, "champ_destination")->text().toUtf8().constData());
                    fflush(stdout);
                }
            });
        QTest::qWait(700);
        const bool vide = app->comptes()->lister().isEmpty()
                          && app->transactions()->rechercher(FiltreTransactions()).isEmpty()
                          && app->budgets()->lister().isEmpty();
        const bool sauvegarde = QFileInfo::exists(destination);
        const QString message = f->statusBar()->currentMessage();
        capturer(f, QStringLiteral("annexe_apres_reinitialisation.png"));
        const bool ok = vide && sauvegarde && !actif_avant_mot && actif_apres_mot
                        && message.contains(QStringLiteral("effacées"));
        verdict("R-16", ok,
                QStringLiteral("bouton rouge inactif avant le mot = %1, actif apres = %2 ; pages vides = %3 ; sauvegarde ecrite = %4 ; barre d'etat = « %5 »")
                    .arg(!actif_avant_mot ? "oui" : "NON", actif_apres_mot ? "oui" : "NON",
                         vide ? "oui" : "NON", sauvegarde ? "oui" : "NON", message));
    }

    // --- R-17 : le filtre de categorie est revenu a « Toutes les catégories »
    {
        aller_a(f, QStringLiteral("Transactions"));
        QComboBox *filtre = liste(pile_page(f, 1), "liste_deroulante_categorie");
        const QString courant = filtre ? filtre->currentText() : QString();
        const bool ok = filtre && filtre->currentIndex() == 0
                        && courant.contains(QStringLiteral("Toutes les catégories"));
        verdict("R-17", ok,
                QStringLiteral("filtre de categorie apres reinitialisation = « %1 » (index %2)")
                    .arg(courant)
                    .arg(filtre ? filtre->currentIndex() : -1));
    }

    // --- R-18 : on recree tout, comme sur une installation neuve
    {
        QWidget *pc = page(f, "PageComptes");
        aller_a(f, QStringLiteral("Comptes"));
        avec_dialogue(
            [&]() { clic(pc, "bouton_ajouter"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_nom"), QStringLiteral("Neuf"));
                saisir(champ(d, "champ_solde_initial"), QStringLiteral("5000"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(400);
        QWidget *pt = pile_page(f, 1);
        aller_a(f, QStringLiteral("Transactions"));
        avec_dialogue(
            [&]() { clic_bouton(bouton_page(pt, {QStringLiteral("Ajouter une opération"), QStringLiteral("Ajouter")}), "Ajouter une opération"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_montant"), QStringLiteral("2500"));
                saisir(champ(d, "champ_description"), QStringLiteral("Après reinit"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(400);
        int systeme = 0;
        for (const Categorie &c : app->categories()->lister())
        {
            if (c.est_systeme)
            {
                ++systeme;
            }
        }
        const bool ok = app->comptes()->lister().size() == 1
                        && app->transactions()->rechercher(FiltreTransactions()).size() == 1
                        && systeme >= 1;
        verdict("R-18", ok,
                QStringLiteral("apres recreation : %1 compte, %2 operation, %3 categorie(s) dont %4 systeme")
                    .arg(app->comptes()->lister().size())
                    .arg(app->transactions()->rechercher(FiltreTransactions()).size())
                    .arg(app->categories()->lister().size())
                    .arg(systeme));
    }

    // --- R-19 : sans sauvegarde, puis sauvegarde en echec
    {
        QAction *reinit = action(f, QStringLiteral("&Réinitialiser les données…"));
        // (a) sans sauvegarde : le mot suffit
        bool actif = false;
        avec_dialogue(
            [&]() { reinit->trigger(); },
            [&](QWidget *d) {
                QLineEdit *mot = champ(d, "champ_confirmation");
                if (!mot)
                {
                    fermer_boite(d);
                    return;
                }
                // Sans sauvegarde : on decoche, puis on tape le mot. C'est seulement
                // alors que le bouton rouge doit s'activer.
                QCheckBox *coche = d->findChild<QCheckBox *>(QStringLiteral("case_sauvegarde"));
                if (coche && coche->isChecked())
                {
                    coche->setChecked(false);
                    QTest::qWait(250);
                }
                saisir(mot, QStringLiteral("EFFACER"));
                QTest::qWait(250);
                QPushButton *effacer = bouton(d, "bouton_effacer");
                actif = effacer && effacer->isEnabled();
                if (actif)
                {
                    effacer->click();
                }
                else
                {
                    fermer_boite(d);
                }
            });
        QTest::qWait(600);
        const bool vide = app->comptes()->lister().isEmpty();

        // (b) sauvegarde impossible : destination dans un dossier en lecture seule
        app->comptes()->creer(QStringLiteral("Temoin"), 1000);
        QDir().mkpath(QStringLiteral("/tmp/recette/lecture_seule"));
        QFile::setPermissions(QStringLiteral("/tmp/recette/lecture_seule"),
                              QFileDevice::ReadOwner | QFileDevice::ExeOwner);
        QString texteEchec;
        bool sansSauvegardePropose = false;
        avec_dialogue(
            [&]() { reinit->trigger(); },
            [&](QWidget *d) {
                if (QFileDialog *fd = qobject_cast<QFileDialog *>(d))
                {
                    fd->selectFile(QStringLiteral("/tmp/recette/lecture_seule/impossible.db"));
                    QTest::qWait(120);
                    valider_selecteur(fd);
                    return;
                }
                if (!champ(d, "champ_confirmation"))
                {
                    fermer_boite(d);
                    return;
                }
                QCheckBox *coche = d->findChild<QCheckBox *>(QStringLiteral("case_sauvegarde"));
                if (coche)
                {
                    coche->setChecked(true);
                    QTest::qWait(150);
                }
                if (DialogueReinitialisation *dr = qobject_cast<DialogueReinitialisation *>(d))
                {
                    if (champ(d, "champ_destination")->text().isEmpty())
                    {
                        dr->definir_destination(
                            QStringLiteral("/tmp/recette/lecture_seule/impossible.db"));
                        QTest::qWait(250);
                    }
                }
                saisir(champ(d, "champ_confirmation"), QStringLiteral("EFFACER"));
                QTest::qWait(200);
                QPushButton *effacer = bouton(d, "bouton_effacer");
                if (effacer && effacer->isEnabled())
                {
                    effacer->click();
                }
                QTest::qWait(500);
                texteEchec = texte_boite(d);
                QPushButton *boutonSans = bouton(d, "bouton_sans_sauvegarde");
                sansSauvegardePropose = boutonSans && boutonSans->isVisible();
                capturer(d, QStringLiteral("annexe_echec_sauvegarde.png"));
                if (QDialog *dialogue = qobject_cast<QDialog *>(d))
                {
                    dialogue->reject();
                }
            });
        QTest::qWait(400);
        QFile::setPermissions(QStringLiteral("/tmp/recette/lecture_seule"),
                              QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                  | QFileDevice::ExeOwner);
        const bool donneesIntactes = app->comptes()->lister().size() == 1;
        const bool ok = vide && actif && donneesIntactes && sansSauvegardePropose;
        verdict("R-19", ok,
                QStringLiteral("sans sauvegarde : le mot suffit = %1, donnees effacees = %2 ; sauvegarde en echec : « %3 », donnees intactes = %4, « Effacer sans sauvegarde » propose = %5")
                    .arg(actif ? "oui" : "NON", vide ? "oui" : "NON", texteEchec,
                         donneesIntactes ? "oui" : "NON", sansSauvegardePropose ? "oui" : "NON"));
    }

    // --- R-20 : deux reinitialisations de suite
    {
        QAction *reinit = action(f, QStringLiteral("&Réinitialiser les données…"));
        bool premiere = false;
        bool seconde = false;
        for (int passage = 0; passage < 2; ++passage)
        {
            bool fait = false;
            avec_dialogue(
                [&]() { reinit->trigger(); },
                [&](QWidget *d) {
                    if (!champ(d, "champ_confirmation"))
                    {
                        fermer_boite(d);
                        return;
                    }
                    QCheckBox *coche = d->findChild<QCheckBox *>(QStringLiteral("case_sauvegarde"));
                    if (coche && coche->isChecked())
                    {
                        coche->setChecked(false);
                        QTest::qWait(150);
                    }
                    saisir(champ(d, "champ_confirmation"), QStringLiteral("EFFACER"));
                    QTest::qWait(200);
                    QPushButton *effacer = bouton(d, "bouton_effacer");
                    if (effacer && effacer->isEnabled())
                    {
                        effacer->click();
                        fait = true;
                    }
                });
            QTest::qWait(600);
            if (passage == 0)
            {
                premiere = fait;
            }
            else
            {
                seconde = fait;
            }
        }
        const bool ok = premiere && seconde && app->comptes()->lister().isEmpty();
        verdict("R-20", ok,
                QStringLiteral("premier passage = %1, second passage = %2, base vide = %3, application vivante = %4")
                    .arg(premiere ? "fait" : "ECHEC", seconde ? "fait" : "ECHEC",
                         app->comptes()->lister().isEmpty() ? "oui" : "non",
                         f->isVisible() ? "oui" : "non"));
    }

    // --- R-21 : le jour de debut de periode survit a la reinitialisation
    {
        const int jour = app->parametres()->jour_debut_mois();
        aller_a(f, QStringLiteral("Réglages"));
        QSpinBox *compteur = page(f, "PageReglages")->findChild<QSpinBox *>(QStringLiteral("compteur_jour"));
        const bool ok = jour == 15 && compteur && compteur->value() == 15;
        verdict("R-21", ok,
                QStringLiteral("jour de debut de periode apres la reinitialisation = %1 (valeur du compteur a l'ecran = %2)")
                    .arg(jour)
                    .arg(compteur ? compteur->value() : -1));
    }

    // =====================================================================
    // BLOC 5 — menus, fermeture, cas limites (R-22 a R-26)
    // =====================================================================
    // --- R-22 : la boite A propos
    {
        QAction *aPropos = action(f, QStringLiteral("À &propos de Ca$hfl00d"));
        QString texte;
        QString titre;
        avec_dialogue(
            [&]() { aPropos->trigger(); },
            [&](QWidget *d) {
                titre = d->windowTitle();
                texte = texte_boite(d);
                capturer(d, QStringLiteral("08_a_propos.png"));
                fermer_boite(d);
            });
        const bool ok = texte.contains(QStringLiteral("Groupe 16"))
                        && texte.contains(QStringLiteral("0.7"))
                        && texte.contains(QStringLiteral("Qt"));
        verdict("R-22", ok,
                QStringLiteral("boite « %1 » : %2")
                    .arg(titre, texte.left(260)));
    }

    // --- R-23 : quitter (le menu et le raccourci passent par la meme action)
    {
        const int dialoguesAvant = g_dialoguesVus.size();
        f->close();
        QTest::qWait(300);
        const bool fermee = !f->isVisible();
        const bool rienDemande = g_dialoguesVus.size() == dialoguesAvant;
        verdict("R-23", fermee && rienDemande,
                QStringLiteral("fenetre fermee = %1 ; confirmation demandee = %2 ; dialogues pendant la fermeture = [%3]")
                    .arg(fermee ? "oui" : "NON", rienDemande ? "non" : "OUI",
                         QStringList(g_dialoguesVus.mid(dialoguesAvant)).join(QStringLiteral(", "))));
    }

    // --- R-24 : la base impossible a ouvrir
    {
        const QString dossier = QStringLiteral("/tmp/recette/base_cassee");
        QDir(dossier).removeRecursively();
        QDir().mkpath(dossier + QStringLiteral("/cashflood.db")); // un DOSSIER a la place du fichier
        std::unique_ptr<Application> cassee(new Application(dossier + QStringLiteral("/cashflood.db")));
        cassee->montrer();
        FenetrePrincipale *fc = cassee->fenetre();
        QStringList textes;
        for (QLabel *l : fc->findChildren<QLabel *>())
        {
            if (l->isVisible() && !l->text().isEmpty())
            {
                textes << l->text();
            }
        }
        const QString tout = textes.join(QStringLiteral(" | "));
        const bool ok = !cassee->est_ouverte()
                        && tout.contains(QStringLiteral("n'a pas pu être ouverte"))
                        && tout.contains(QStringLiteral("cashflood.db"));
        capturer(fc, QStringLiteral("annexe_base_indisponible.png"));
        verdict("R-24", ok,
                QStringLiteral("base ouverte = %1 ; page affichee = « %2 »")
                    .arg(cassee->est_ouverte() ? "OUI" : "non", tout.left(300)));
        cassee->fermer();
        QDir(dossier).removeRecursively();
    }

    // --- R-25 : redimensionner
    {
        app.reset(new Application(chemin));
        app->montrer();
        f = app->fenetre();
        f->resize(760, 560);
        QTest::qWait(400);
        const int largeurPetite = f->findChild<QWidget *>(QStringLiteral("PageComptes"))
                                      ->geometry().width();
        const bool barreVisible = f->statusBar()->isVisible();
        capturer(f, QStringLiteral("annexe_petite_fenetre.png"));
        f->showFullScreen();
        QTest::qWait(400);
        const bool barreVisiblePlein = f->statusBar()->isVisible();
        f->showNormal();
        QTest::qWait(300);
        const bool ok = barreVisible && barreVisiblePlein && largeurPetite > 400;
        verdict("R-25", ok,
                QStringLiteral("petite fenetre : page large de %1 px, barre d'etat visible = %2 ; plein ecran : barre d'etat visible = %3")
                    .arg(largeurPetite)
                    .arg(barreVisible ? "oui" : "NON", barreVisiblePlein ? "oui" : "NON"));
    }

    // --- R-26 : le parcours final, une donnee par page
    {
        const int avant = g_dialoguesVus.size();
        const QStringList pages = {QStringLiteral("Comptes"), QStringLiteral("Transactions"),
                                   QStringLiteral("Budgets"), QStringLiteral("Catégories"),
                                   QStringLiteral("Réglages")};
        QStringList vues;
        for (const QString &nom : pages)
        {
            aller_a(f, nom);
            vues << titre_page(f);
        }
        // une creation par page
        aller_a(f, QStringLiteral("Comptes"));
        avec_dialogue(
            [&]() { clic(page(f, "PageComptes"), "bouton_ajouter"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_nom"), QStringLiteral("Parcours"));
                saisir(champ(d, "champ_solde_initial"), QStringLiteral("3000"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(300);
        aller_a(f, QStringLiteral("Catégories"));
        avec_dialogue(
            [&]() { clic(page(f, "PageCategories"), "bouton_ajouter"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_nom"), QStringLiteral("Parcours cat"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(300);
        aller_a(f, QStringLiteral("Transactions"));
        avec_dialogue(
            [&]() { clic_bouton(bouton_page(pile_page(f, 1), {QStringLiteral("Ajouter une opération"), QStringLiteral("Ajouter")}), "Ajouter une opération"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_montant"), QStringLiteral("1200"));
                saisir(champ(d, "champ_description"), QStringLiteral("Parcours"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(300);
        const bool donnees = app->comptes()->lister().size() == 1
                             && app->transactions()->rechercher(FiltreTransactions()).size() == 1;
        // et la sauvegarde de fin
        QAction *sauvegarder = action(f, QStringLiteral("&Sauvegarder la base…"));
        QString cheminSauvegarde;
        avec_dialogue(
            [&]() { sauvegarder->trigger(); },
            [&](QWidget *d) {
                if (QFileDialog *fd = qobject_cast<QFileDialog *>(d))
                {
                    // Meme geste qu'en R-09 : le nom se tape dans le champ. `selectFile()`
                    // laisse le nom propose, et si ce nom existe deja le dialogue demande
                    // une confirmation que le pilote ne sait pas rendre (mesure du 08/12 :
                    // R-26 restait bloque sur « already exists »).
                    saisir_destination(fd, QStringLiteral("/tmp/recette/parcours.db"));
                    valider_selecteur(fd);
                }
                else
                {
                    cheminSauvegarde = texte_boite(d);
                    fermer_boite(d);
                }
            });
        printf("   R-26 : message de sauvegarde = « %s »\n", cheminSauvegarde.toUtf8().constData());
        fflush(stdout);
        QTest::qWait(300);
        const QStringList pendant = g_dialoguesVus.mid(avant);
        bool erreur = false;
        for (const QString &t : pendant)
        {
            if (t.contains(QStringLiteral("Erreur")) || t.contains(QStringLiteral("Impossible"))
                || t.contains(QStringLiteral("Aucun compte")))
            {
                erreur = true;
            }
        }
        const bool ok = donnees && !erreur && vues.size() == 5
                        && cheminSauvegarde.contains(QStringLiteral("Sauvegarde enregistrée"));
        verdict("R-26", ok,
                QStringLiteral("5 pages parcourues (%1) ; 1 creation par page = %2 ; sauvegarde faite ; dialogue d'erreur = %3 ; dialogues vus = %4")
                    .arg(vues.join(QStringLiteral(" / ")), donnees ? "oui" : "NON",
                         erreur ? "OUI" : "aucun", pendant.join(QStringLiteral(", "))));
    }

    // =====================================================================
    // BLOC 3 — export CSV des operations affichees (R-27, BO-2 / S10b)
    // =====================================================================
    {
        aller_a(f, QStringLiteral("Transactions"));
        QWidget *page_transactions = pile_page(f, 1);

        // 1) on pose un filtre de TYPE, et on garde le premier qui laisse des lignes a
        // l'ecran. Pourquoi pas un filtre en dur : le jeu de la recette ne contient que des
        // depenses a cet instant, et un filtre a zero ligne ne prouve rien.
        QComboBox *type = liste(page_transactions, "liste_deroulante_type");
        QString filtre_pose = QStringLiteral("(aucun)");
        int affichees = -1;
        if (type != nullptr)
        {
            for (int i = 0; i < type->count() && affichees <= 0; ++i)
            {
                type->setCurrentIndex(i);
                QTest::qWait(150);
                const int lignes_vues = compter_lignes(page_transactions);
                if (lignes_vues > 0)
                {
                    affichees = lignes_vues;
                    filtre_pose = type->currentText();
                }
            }
            if (affichees <= 0)
            {
                type->setCurrentIndex(0);
                QTest::qWait(150);
                affichees = compter_lignes(page_transactions);
                filtre_pose = type->currentText();
            }
        }
        else
        {
            affichees = compter_lignes(page_transactions);
        }

        const QString destination = QStringLiteral("/tmp/recette/export.csv");
        QFile::remove(destination);
        QAction *exporter = action(f, QStringLiteral("&Exporter les opérations affichées…"));
        bool dialogue_vu = false;
        avec_dialogue(
            [&]() { exporter->trigger(); },
            [&](QWidget *d) {
                if (QFileDialog *fd = qobject_cast<QFileDialog *>(d))
                {
                    dialogue_vu = true;
                    // Le nom se TAPE dans le champ : selectFile() n'ecrase pas un nom deja
                    // propose (mesure du 07/12).
                    const QFileInfo cible(destination);
                    fd->setDirectory(cible.absolutePath());
                    if (QLineEdit *champ_nom =
                            fd->findChild<QLineEdit *>(QStringLiteral("fileNameEdit")))
                    {
                        champ_nom->setText(cible.fileName());
                        champ_nom->setFocus();
                    }
                    QTest::qWait(100);
                    valider_selecteur(fd);
                }
                else
                {
                    fermer_boite(d);
                }
            });
        QTest::qWait(400);

        // 2) on relit le fichier ecrit, octet par octet.
        QFile fichier(destination);
        QStringList lignes;
        bool bom = false;
        if (fichier.open(QIODevice::ReadOnly))
        {
            const QByteArray octets = fichier.readAll();
            fichier.close();
            bom = octets.startsWith("\xEF\xBB\xBF");
            // Meme regle que dans test_export_csv.cpp : pas d'option SkipEmptyParts, dont le
            // nom depend de la version de Qt (5.12 contre 5.14). Le pilote doit compiler sur
            // les deux postes du binome, sinon la recette ne se rejoue pas.
            lignes.clear();
            for (const QString &ligne : QString::fromUtf8(octets.mid(bom ? 3 : 0)).split('\n')) {
                if (!ligne.isEmpty()) {
                    lignes.append(ligne);
                }
            }
        }

        // 3) l'en-tete, le nombre de lignes, et le type de chaque ligne.
        const bool entete = !lignes.isEmpty()
                            && lignes.first()
                                   == QStringLiteral(
                                       "Date;Type;Catégorie;Compte;Montant;Description");
        int revenus = 0;
        int depenses = 0;
        for (int i = 1; i < lignes.size(); ++i)
        {
            if (lignes.at(i).contains(QStringLiteral(";Revenu;")))
            {
                ++revenus;
            }
            if (lignes.at(i).contains(QStringLiteral(";Dépense;")))
            {
                ++depenses;
            }
        }
        // Remettre le filtre a zero : un pilote qui laisse un filtre pose fait echouer la
        // prochaine lecture.
        if (type != nullptr)
        {
            type->setCurrentIndex(0);
        }

        const int lignes_ecrites = qMax(0, lignes.size() - 1);
        // Le critere : autant de lignes ecrites que de lignes AFFICHEES, et chaque ligne
        // porte un type connu (aucune ligne vide, aucun en-tete recopie).
        const bool ok = dialogue_vu && bom && entete && affichees > 0
                        && lignes_ecrites == affichees && (revenus + depenses) == lignes_ecrites;
        verdict("R-27", ok,
                QStringLiteral("filtre « %1 » : %2 ligne(s) affichee(s) -> %3 ecrite(s) "
                               "(%4 revenu(s), %5 depense(s)) ; selecteur vu = %6 ; BOM = %7 ; "
                               "en-tete = %8")
                    .arg(filtre_pose)
                    .arg(affichees)
                    .arg(lignes_ecrites)
                    .arg(revenus)
                    .arg(depenses)
                    .arg(dialogue_vu ? "oui" : "NON", bom ? "oui" : "NON", entete ? "oui" : "NON"));
    }

    // =====================================================================
    // BLOC 6 — couleurs des categories (R-28, BO-3 / BO3-02)
    // =====================================================================
    {
        aller_a(f, QStringLiteral("Catégories"));
        QWidget *pcat = page(f, "PageCategories");
        QTableView *tableau = pcat->findChild<QTableView *>(QStringLiteral("tableau_categories"));

        // 1) creer une categorie en CHOISISSANT une teinte dans le dialogue : la 7e pastille
        // (indice 6, #bf5af2), au milieu de la rangee, pour ne pas tomber sur la premiere ni
        // sur « aucune » par accident.
        QString couleur_choisie;
        avec_dialogue(
            [&]() { clic(pcat, "bouton_ajouter"); },
            [&](QWidget *d) {
                saisir(champ(d, "champ_nom"), QStringLiteral("Couleur R-28"));
                if (QAbstractButton *pastille =
                        d->findChild<QAbstractButton *>(QStringLiteral("boutonCouleur6")))
                {
                    couleur_choisie = pastille->property("couleur").toString();
                    pastille->click();
                }
                QTest::qWait(100);
                capturer(d, QStringLiteral("r28_dialogue_couleur.png"));
                bouton(d, "bouton_valider")->click();
            });
        QTest::qWait(400);

        // 2) la pastille est dans le TABLEAU des categories : decoration non nulle sur la
        // colonne du nom, et nulle ailleurs (aucune colonne ajoutee, decision D3).
        int ligne = -1;
        bool pastille_tableau = false;
        bool decoree_ailleurs = false;
        if (tableau != nullptr && tableau->model() != nullptr)
        {
            for (int i = 0; i < tableau->model()->rowCount(); ++i)
            {
                if (tableau->model()->index(i, 0).data().toString()
                    == QStringLiteral("Couleur R-28"))
                {
                    ligne = i;
                    pastille_tableau =
                        tableau->model()->index(i, 0).data(Qt::DecorationRole).isValid();
                    decoree_ailleurs =
                        tableau->model()->index(i, 2).data(Qt::DecorationRole).isValid();
                    break;
                }
            }
        }
        if (ligne >= 0)
        {
            tableau->selectRow(ligne);
        }
        QTest::qWait(200);
        capturer(f, QStringLiteral("r28_page_categories.png"));

        // 3) la MEME pastille dans la liste deroulante des categories de la page Transactions :
        // c'est la ou le delegue de rendu travaille.
        aller_a(f, QStringLiteral("Transactions"));
        QComboBox *filtre = liste(pile_page(f, 1), "liste_deroulante_categorie");
        bool pastille_filtre = false;
        bool delegue_pose = false;
        if (filtre != nullptr)
        {
            delegue_pose = filtre->itemDelegate() != nullptr
                           && qobject_cast<const DeleguePastille *>(filtre->itemDelegate())
                                  != nullptr;
            for (int i = 0; i < filtre->count(); ++i)
            {
                if (filtre->itemText(i) == QStringLiteral("Couleur R-28"))
                {
                    pastille_filtre = !filtre->itemIcon(i).isNull();
                }
            }
        }

        // 4) la couleur tient apres REDEMARRAGE : on ferme, on reassemble sur le meme fichier.
        app->fermer();
        app.reset(new Application(chemin));
        app->montrer();
        f = app->fenetre();
        aller_a(f, QStringLiteral("Catégories"));
        bool pastille_apres = false;
        QWidget *pcat2 = page(f, "PageCategories");
        QTableView *tableau2 = pcat2->findChild<QTableView *>(QStringLiteral("tableau_categories"));
        if (tableau2 != nullptr && tableau2->model() != nullptr)
        {
            for (int i = 0; i < tableau2->model()->rowCount(); ++i)
            {
                if (tableau2->model()->index(i, 0).data().toString()
                    == QStringLiteral("Couleur R-28"))
                {
                    pastille_apres =
                        tableau2->model()->index(i, 0).data(Qt::DecorationRole).isValid();
                }
            }
        }
        QString couleur_relue;
        for (const Categorie &c : app->categories()->lister())
        {
            if (c.nom == QStringLiteral("Couleur R-28"))
            {
                couleur_relue = c.couleur;
            }
        }
        capturer(f, QStringLiteral("r28_apres_relance.png"));

        const bool ok = !couleur_choisie.isEmpty() && couleur_relue == couleur_choisie
                        && pastille_tableau && !decoree_ailleurs && pastille_filtre
                        && delegue_pose && pastille_apres;
        verdict("R-28", ok,
                QStringLiteral("couleur choisie = %1 ; pastille dans le tableau = %2 ; ailleurs "
                               "dans la ligne = %3 ; pastille dans le filtre = %4 ; delegue de "
                               "pastille pose = %5 ; apres relance : couleur relue = %6, pastille "
                               "= %7")
                    .arg(couleur_choisie)
                    .arg(pastille_tableau ? "oui" : "NON")
                    .arg(decoree_ailleurs ? "OUI (defaut)" : "non")
                    .arg(pastille_filtre ? "oui" : "NON")
                    .arg(delegue_pose ? "oui" : "NON")
                    .arg(couleur_relue.isEmpty() ? QStringLiteral("(aucune)") : couleur_relue)
                    .arg(pastille_apres ? "oui" : "NON"));
    }

    printf("\nTOTAUX : %d PASS, %d FAIL  (%d lignes)\n", g_pass, g_fail, g_pass + g_fail);
    fflush(stdout);

    app->fermer();
    return g_fail == 0 ? 0 : 1;
}
