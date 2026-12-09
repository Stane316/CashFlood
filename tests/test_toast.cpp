// ----------------------------------------------------------------------------
// test_toast.cpp
// Rôle    : verifier les notifications ephemeres (N-6) : contenu, variantes, empilement,
//           expiration, action « Annuler », et le fait qu'elles ne prennent jamais le focus.
// Module : M8-U (socle visuel) — sprint 07
// Auteur : Stane            Date : 11/12/2026
// Remarque : ces cas ne mesurent pas l'esthetique. Ils verifient ce qui est verifiable : ce
//            que le toast dit, combien sont visibles, quand il disparait, et ce qu'il ne
//            prend pas.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "ui/theme.h"
#include "ui/widgets/toast.h"

class TestToast : public QObject
{
    Q_OBJECT

private:
    // Le parent d'une pile : la zone de contenu de la fenetre, dans un test.
    QWidget *m_zone = nullptr;
    PileToasts *m_pile = nullptr;

    QLabel *etiquette(Toast *toast, const char *nom) const
    {
        return toast->findChild<QLabel *>(QString::fromLatin1(nom));
    }

private slots:
    void initTestCase()
    {
        Theme::appliquer(Theme::Mode::Clair);
    }

    void init()
    {
        m_zone = new QWidget;
        m_zone->setObjectName(QStringLiteral("zoneDeTest"));
        m_zone->resize(960, 600);
        m_pile = new PileToasts(m_zone);
        m_zone->show();
        QTest::qWaitForWindowExposed(m_zone);
    }

    void cleanup()
    {
        delete m_pile;
        delete m_zone;
        m_pile = nullptr;
        m_zone = nullptr;
    }

    // ---- 1. ce que le toast dit -------------------------------------------

    void un_toast_dit_son_texte_et_le_mot_de_sa_variante()
    {
        Toast *toast = m_pile->notifier(QStringLiteral("Opération enregistrée"),
                                        Toast::Type::succes);
        QVERIFY(toast != nullptr);
        QCOMPARE(toast->texte(), QStringLiteral("Opération enregistrée"));
        // La couleur ne porte jamais l'information seule : le mot est ecrit.
        QCOMPARE(toast->mot(), QStringLiteral("Enregistré"));
        QCOMPARE(toast->type(), Toast::Type::succes);
        QVERIFY(etiquette(toast, "toastTexte") != nullptr);
        QVERIFY(etiquette(toast, "toastMot") != nullptr);
    }

    void chaque_variante_a_son_mot_et_sa_propriete_de_style()
    {
        Toast *succes = m_pile->notifier(QStringLiteral("a"), Toast::Type::succes);
        QCOMPARE(succes->property("variante").toString(), QStringLiteral("toastSucces"));

        Toast *info = m_pile->notifier(QStringLiteral("b"), Toast::Type::info);
        QCOMPARE(info->mot(), QStringLiteral("Information"));
        QCOMPARE(info->property("variante").toString(), QStringLiteral("toastInfo"));

        Toast *attention = m_pile->notifier(QStringLiteral("c"), Toast::Type::avertissement);
        QCOMPARE(attention->mot(), QStringLiteral("Attention"));
        QCOMPARE(attention->property("variante").toString(), QStringLiteral("toastAvertissement"));

        // Le quatrieme n'est pas encore un toast : il attend son tour (voir plus bas).
        QCOMPARE(m_pile->nombre_visibles(), 3);
        Toast *erreur = m_pile->notifier(QStringLiteral("d"), Toast::Type::erreur);
        QVERIFY(erreur == nullptr);
        QCOMPARE(m_pile->nombre_en_attente(), 1);
    }

    // ---- 2. l'empilement --------------------------------------------------

    void trois_toasts_visibles_au_maximum()
    {
        m_pile->notifier(QStringLiteral("un"), Toast::Type::succes);
        m_pile->notifier(QStringLiteral("deux"), Toast::Type::info);
        m_pile->notifier(QStringLiteral("trois"), Toast::Type::avertissement);
        Toast *quatrieme = m_pile->notifier(QStringLiteral("quatre"), Toast::Type::erreur);

        QCOMPARE(m_pile->nombre_visibles(), 3);
        QCOMPARE(m_pile->nombre_en_attente(), 1);
        // Une demande en attente n'est pas encore un widget : rien a cliquer, rien a lire.
        QVERIFY(quatrieme == nullptr);

        // Quand le premier s'en va, le quatrieme prend sa place. On attend la FIN de la file
        // d'attente : le nombre de visibles, lui, reste a 3 des le debut (c'est tout l'objet
        // du cas), il ne prouve donc rien a lui seul.
        m_pile->toasts_visibles().first()->expirer();
        QTRY_COMPARE_WITH_TIMEOUT(m_pile->nombre_en_attente(), 0, 3000);
        QCOMPARE(m_pile->nombre_visibles(), 3);
    }

    void les_toasts_ne_se_chevauchent_pas()
    {
        Toast *premier = m_pile->notifier(QStringLiteral("un"), Toast::Type::succes);
        Toast *second = m_pile->notifier(QStringLiteral("deux"), Toast::Type::info);
        QVERIFY(premier->geometry().bottom() < second->geometry().top()
                || second->geometry().bottom() < premier->geometry().top());
    }

    void un_toast_identique_est_rafraichi_et_non_duplique()
    {
        Toast *premier = m_pile->notifier(QStringLiteral("Opération enregistrée"),
                                         Toast::Type::succes);
        Toast *second = m_pile->notifier(QStringLiteral("Opération enregistrée"),
                                         Toast::Type::succes);
        QCOMPARE(m_pile->nombre_visibles(), 1);
        QCOMPARE(premier, second);
    }

    // ---- 3. le temps ------------------------------------------------------

    void les_durees_sont_celles_de_la_fiche()
    {
        QCOMPARE(int(Toast::DUREE_STANDARD), 4000);
        QCOMPARE(int(Toast::DUREE_ANNULABLE), 6000);
    }

    void un_toast_disparait_apres_sa_duree()
    {
        // Duree courte pour que le cas reste rapide : ce qui est verifie, c'est que la
        // minuterie fait bien disparaitre le toast, pas la valeur de 4 s (verifiee au-dessus).
        m_pile->notifier(QStringLiteral("éphémère"), Toast::Type::succes, QString(), 200);
        QCOMPARE(m_pile->nombre_visibles(), 1);
        QTRY_COMPARE_WITH_TIMEOUT(m_pile->nombre_visibles(), 0, 3000);
    }

    // ---- 4. l'action « Annuler » -----------------------------------------

    void l_action_annuler_n_existe_que_si_on_la_demande()
    {
        Toast *sans = m_pile->notifier(QStringLiteral("enregistré"), Toast::Type::succes);
        QVERIFY(!sans->a_action());

        Toast *avec = m_pile->notifier(QStringLiteral("supprimé"), Toast::Type::succes,
                                      QStringLiteral("Annuler"));
        QVERIFY(avec->a_action());
        QCOMPARE(avec->bouton_action()->text(), QStringLiteral("Annuler"));
    }

    void un_toast_d_erreur_ne_propose_jamais_d_annulation()
    {
        // Un echec ne s'annule pas : il se constate. Le texte reste jusqu'a la fin du delai.
        Toast *erreur = m_pile->notifier(QStringLiteral("Sauvegarde impossible"),
                                         Toast::Type::erreur);
        QVERIFY(!erreur->a_action());
    }

    void cliquer_annuler_emet_le_signal_et_ferme_le_toast()
    {
        Toast *toast = m_pile->notifier(QStringLiteral("Transaction supprimée"),
                                        Toast::Type::succes, QStringLiteral("Annuler"),
                                        Toast::DUREE_ANNULABLE);
        QSignalSpy espion(toast, &Toast::action_demandee);
        QTest::mouseClick(toast->bouton_action(), Qt::LeftButton);
        QCOMPARE(espion.count(), 1);
        QTRY_COMPARE_WITH_TIMEOUT(m_pile->nombre_visibles(), 0, 3000);
    }

    // ---- 5. le focus, et la place ---------------------------------------

    void un_toast_ne_prend_jamais_le_focus()
    {
        auto *champ = new QLineEdit(m_zone);
        champ->setObjectName(QStringLiteral("champDeSaisie"));
        champ->setGeometry(10, 10, 200, 30);
        champ->show();
        champ->setFocus();
        QCOMPARE(QApplication::focusWidget(), champ);

        Toast *toast = m_pile->notifier(QStringLiteral("Opération enregistrée"),
                                        Toast::Type::succes, QStringLiteral("Annuler"));
        QCOMPARE(int(toast->focusPolicy()), int(Qt::NoFocus));
        QCOMPARE(int(m_pile->focusPolicy()), int(Qt::NoFocus));
        QCOMPARE(int(toast->bouton_action()->focusPolicy()), int(Qt::NoFocus));
        // On peut continuer a taper : le focus n'a pas bouge.
        QCOMPARE(QApplication::focusWidget(), champ);
        QTest::keyClicks(champ, QStringLiteral("abc"));
        QCOMPARE(champ->text(), QStringLiteral("abc"));
    }

    void la_pile_se_place_en_bas_a_droite_de_sa_zone()
    {
        m_pile->notifier(QStringLiteral("Opération enregistrée"), Toast::Type::succes);
        m_pile->repositionner();

        const QRect zone = m_zone->rect();
        const QRect pile = m_pile->geometry();
        QCOMPARE(pile.right(), zone.right() - int(PileToasts::MARGE));
        QCOMPARE(pile.bottom(), zone.bottom() - int(PileToasts::MARGE));
    }

    void la_pile_tient_dans_une_fenetre_de_960_par_600()
    {
        // Cas limite de la fiche : la pile ne doit recouvrir ni le dock ni la barre d'etat.
        // La zone de test est la zone de contenu (dock et barre d'etat sont en dehors), donc
        // la verification utile est : la pile reste ENTIEREMENT dans la zone.
        m_zone->resize(960, 600);
        QTest::qWait(50);
        m_pile->notifier(QStringLiteral("une alerte de budget assez longue pour occuper deux "
                                        "lignes, comme un nom de budget suivi de son pourcentage"),
                         Toast::Type::avertissement);
        m_pile->notifier(QStringLiteral("Transaction supprimée"), Toast::Type::succes,
                         QStringLiteral("Annuler"), Toast::DUREE_ANNULABLE);
        m_pile->repositionner();

        const QRect zone = m_zone->rect();
        const QRect pile = m_pile->geometry();
        QVERIFY(zone.contains(pile));
        QVERIFY(pile.width() <= zone.width() - 2 * int(PileToasts::MARGE));
        QVERIFY(pile.height() <= zone.height() - 2 * int(PileToasts::MARGE));
    }

    void vider_ferme_tout()
    {
        m_pile->notifier(QStringLiteral("un"), Toast::Type::succes);
        m_pile->notifier(QStringLiteral("deux"), Toast::Type::info);
        m_pile->vider();
        QCOMPARE(m_pile->nombre_visibles(), 0);
        QCOMPARE(m_pile->nombre_en_attente(), 0);
        QVERIFY(!m_pile->isVisible());
    }
};

QTEST_MAIN(TestToast)
#include "test_toast.moc"
