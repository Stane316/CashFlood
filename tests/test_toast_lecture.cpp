// Rôle : tests complémentaires de durée, pause, reprise et fermeture clavier.
// Module : notifications UX   Auteur : équipe Ca$hfl00d
#include <QtTest>
#include <QApplication>
#include <QElapsedTimer>
#include <QPushButton>
#include <QLineEdit>
#include <QTimer>
#include <QThread>
#include <QDir>
#include "ui/theme.h"
#include "ui/widgets/toast.h"
class TestToastLecture : public QObject
{
    Q_OBJECT
private slots:
    void durees_par_type()
    {
        QCOMPARE(Toast::duree_par_type(Toast::Type::succes), 5000);
        QCOMPARE(Toast::duree_par_type(Toast::Type::info), 5000);
        QCOMPARE(Toast::duree_par_type(Toast::Type::avertissement), 7000);
        QCOMPARE(Toast::duree_par_type(Toast::Type::erreur), 8000);
    }
    void pause_survol_et_reprise_du_restant()
    {
        Toast toast; toast.show(); toast.afficher(QStringLiteral("Lecture"), Toast::Type::info, QString(), 450);
        QSignalSpy termine(&toast, &Toast::termine);
        QPushButton *fermer = toast.findChild<QPushButton *>(QStringLiteral("toastFermer")); QVERIFY(fermer);
        QTest::qWait(30);
        QFocusEvent sortie_focus(QEvent::FocusOut); QApplication::sendEvent(fermer, &sortie_focus);
        QTest::qWait(150);
        QEvent entree(QEvent::Enter); QApplication::sendEvent(&toast, &entree);
        QTest::qWait(550); QCOMPARE(termine.count(), 0);
        QElapsedTimer chrono; chrono.start();
        QEvent sortie(QEvent::Leave); QApplication::sendEvent(&toast, &sortie);
        QTest::qWait(150); QCOMPARE(termine.count(), 0);
        QTRY_COMPARE_WITH_TIMEOUT(termine.count(), 1, 1000);
        qInfo() << "Durée après reprise, fondu inclus (ms) :" << chrono.elapsed();
        QVERIFY(chrono.elapsed() < 650); // le délai n'a pas redémarré à 450 ms

    }
    void pause_focus_et_fermeture()
    {
        Toast toast; toast.show(); toast.afficher(QStringLiteral("Lecture"), Toast::Type::info, QString(), 250);
        QPushButton *bouton = toast.findChild<QPushButton *>(QStringLiteral("toastFermer")); QVERIFY(bouton);
        QSignalSpy termine(&toast, &Toast::termine);
        QFocusEvent focus(QEvent::FocusIn); QApplication::sendEvent(bouton, &focus);
        QTest::qWait(400); QCOMPARE(termine.count(), 0);
        QTest::mouseClick(bouton, Qt::LeftButton);
        QTRY_COMPARE_WITH_TIMEOUT(termine.count(), 1, 1000);
    }
    void durees_explicites_y_compris_zero()
    {
        Toast toast;
        QTimer *minuteur = toast.findChild<QTimer *>();
        QVERIFY(minuteur);
        toast.afficher(QStringLiteral("explicit"), Toast::Type::erreur, QString(), 1234);
        QCOMPARE(minuteur->interval(), 1234);
        toast.afficher(QStringLiteral("zero"), Toast::Type::erreur, QString(), 0);
        QCOMPARE(minuteur->interval(), int(Toast::DUREE_STANDARD));
        toast.afficher(QStringLiteral("negatif"), Toast::Type::erreur, QString(), -42);
        QCOMPARE(minuteur->interval(), int(Toast::DUREE_STANDARD));
        toast.afficher(QStringLiteral("auto"), Toast::Type::erreur);
        QCOMPARE(minuteur->interval(), 8000);
        toast.afficher(QStringLiteral("annulation"), Toast::Type::succes, QStringLiteral("Annuler"), Toast::DUREE_ANNULABLE);
        QCOMPARE(minuteur->interval(), 6000);
    }
    void clavier_ne_vole_pas_le_focus_et_ferme()
    {
        QWidget zone; zone.resize(700, 500);
        QLineEdit saisie(&zone); saisie.show(); zone.show();
        zone.activateWindow(); saisie.setFocus(); QTest::qWait(30);
        QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(&saisie));
        PileToasts pile(&zone);
        Toast *toast = pile.notifier(QStringLiteral("Clavier"), Toast::Type::info, QString(), 2000);
        QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(&saisie));
        QPushButton *fermer = toast->findChild<QPushButton *>(QStringLiteral("toastFermer"));
        QVERIFY(fermer); QCOMPARE(fermer->accessibleName(), QStringLiteral("Fermer la notification"));
        QTest::keyClick(&saisie, Qt::Key_Tab);
        QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(fermer));
        QTest::keyClick(fermer, Qt::Key_Space);
        QTRY_COMPARE_WITH_TIMEOUT(pile.nombre_visibles(), 0, 1000);
    }
    void pause_survol_et_focus_se_cumulent()
    {
        Toast toast; toast.afficher(QStringLiteral("Deux pauses"), Toast::Type::info, QString(), 300);
        QPushButton *fermer = toast.findChild<QPushButton *>(QStringLiteral("toastFermer")); QVERIFY(fermer);
        QEvent entree(QEvent::Enter); QApplication::sendEvent(&toast, &entree);
        QFocusEvent focus(QEvent::FocusIn); QApplication::sendEvent(fermer, &focus);
        QEvent sortie(QEvent::Leave); QApplication::sendEvent(&toast, &sortie);
        QTest::qWait(400); QVERIFY(!toast.est_termine());
        QFocusEvent perte(QEvent::FocusOut); QApplication::sendEvent(fermer, &perte);
        QSignalSpy termine(&toast, &Toast::termine);
        QTRY_COMPARE_WITH_TIMEOUT(termine.count(), 1, 1200);
    }
    void clic_action_unique_pendant_fondu()
    {
        Toast toast; toast.afficher(QStringLiteral("Suppression"), Toast::Type::succes, QStringLiteral("Annuler"), 6000);
        QSignalSpy action(&toast, &Toast::action_demandee);
        toast.bouton_action()->click(); toast.bouton_action()->click();
        QCOMPARE(action.count(), 1);
    }
    void file_et_rafraichissement_restent_stables()
    {
        QWidget zone; zone.resize(800,600); zone.show(); PileToasts pile(&zone);
        Toast *un = pile.notifier(QStringLiteral("un"), Toast::Type::info, QString(), 4000);
        pile.notifier(QStringLiteral("deux"), Toast::Type::info, QString(), 4000);
        pile.notifier(QStringLiteral("trois"), Toast::Type::info, QString(), 4000);
        QVERIFY(!pile.notifier(QStringLiteral("quatre"), Toast::Type::info, QString(), 4000));
        QCOMPARE(pile.nombre_en_attente(), 1);
        QCOMPARE(pile.notifier(QStringLiteral("un"), Toast::Type::info, QString(), 4000), un);
        QCOMPARE(pile.nombre_visibles(), 3);
        un->expirer(); QTRY_COMPARE_WITH_TIMEOUT(pile.nombre_en_attente(), 0, 1000);
        QCOMPARE(pile.nombre_visibles(), 3);
        pile.vider(); QCOMPARE(pile.nombre_visibles(), 0); QCOMPARE(pile.nombre_en_attente(), 0);
    }
    void action_garde_sa_duree_reelle_sans_pause()
    {
        Toast toast; toast.afficher(QStringLiteral("Undo"), Toast::Type::succes, QStringLiteral("Annuler"), 300);
        QSignalSpy termine(&toast, &Toast::termine);
        QEvent entree(QEvent::Enter); QApplication::sendEvent(&toast, &entree);
        QPushButton *fermer = toast.findChild<QPushButton *>(QStringLiteral("toastFermer"));
        QFocusEvent focus(QEvent::FocusIn); QApplication::sendEvent(fermer, &focus);
        QTRY_COMPARE_WITH_TIMEOUT(termine.count(), 1, 1100);
    }
    void action_refusee_si_minuteur_retarde_par_boucle_bloquee()
    {
        Toast toast; toast.afficher(QStringLiteral("Undo"), Toast::Type::succes, QStringLiteral("Annuler"), 100);
        QSignalSpy action(&toast, &Toast::action_demandee);
        QThread::msleep(200); // Aucun evenement QTimer n'a pu etre distribue.
        QVERIFY(toast.bouton_action()->isEnabled());
        toast.bouton_action()->click();
        QCOMPARE(action.count(), 0); QVERIFY(!toast.bouton_action()->isEnabled());
    }
    void six_secondes_reelles_meme_au_survol()
    {
        Toast toast; toast.afficher(QStringLiteral("Undo six secondes"), Toast::Type::succes,
                                   QStringLiteral("Annuler"), Toast::DUREE_ANNULABLE);
        QEvent entree(QEvent::Enter); QApplication::sendEvent(&toast, &entree);
        QTest::qWait(5200); QVERIFY(toast.bouton_action()->isEnabled());
        QTRY_VERIFY_WITH_TIMEOUT(!toast.bouton_action()->isEnabled(), 1800);
    }
    void aucune_action_factice_si_trois_actions_distinctes()
    {
        QWidget zone; zone.resize(800,600); zone.show(); PileToasts pile(&zone);
        for (int i=0; i<3; ++i) QVERIFY(pile.notifier(QString::number(i), Toast::Type::succes, QStringLiteral("Annuler"), 10000));
        QVERIFY(!pile.notifier_prioritaire(QStringLiteral("quatre"), Toast::Type::succes, QStringLiteral("Annuler"), 6000));
        QCOMPARE(pile.nombre_visibles(),3); QCOMPARE(pile.nombre_en_attente(),0);
    }
    void priorite_action_deplace_une_information_en_file()
    {
        QWidget zone; zone.resize(800,600); zone.show(); PileToasts pile(&zone);
        pile.notifier(QStringLiteral("un"), Toast::Type::info, QString(), 5000);
        pile.notifier(QStringLiteral("deux"), Toast::Type::info, QString(), 5000);
        pile.notifier(QStringLiteral("trois"), Toast::Type::info, QString(), 5000);
        Toast *undo = pile.notifier_prioritaire(QStringLiteral("Supprime"), Toast::Type::succes, QStringLiteral("Annuler"), 6000);
        QVERIFY(undo); QCOMPARE(pile.nombre_visibles(), 3); QCOMPARE(pile.nombre_en_attente(), 1);
        QSignalSpy action(undo, &Toast::action_demandee); undo->bouton_action()->click();
        QCOMPARE(action.count(), 1); QTRY_COMPARE_WITH_TIMEOUT(pile.nombre_en_attente(), 0, 1000);
        QCOMPARE(pile.nombre_visibles(), 3);
    }
    void captures_sur_zone_de_test_si_demande()
    {
        const QString dossier = qEnvironmentVariable("S19_CAPTURES");
        if (dossier.isEmpty()) { return; }
        QVERIFY(QDir().mkpath(dossier));
        QWidget zone; zone.resize(960,600); zone.setWindowTitle(QStringLiteral("S19 — banc de test"));
        zone.show(); PileToasts pile(&zone);
        Theme::appliquer(Theme::Mode::Clair);
        pile.notifier(QStringLiteral("Le budget alimentation approche de sa limite."), Toast::Type::avertissement, QString(), 20000);
        pile.notifier(QStringLiteral("Transaction supprimée"), Toast::Type::succes, QStringLiteral("Annuler"), 20000);
        QTest::qWait(100); QVERIFY(zone.grab().save(dossier + QStringLiteral("/toasts-clair-test.png")));
        Theme::appliquer(Theme::Mode::Sombre); QTest::qWait(100);
        QVERIFY(zone.grab().save(dossier + QStringLiteral("/toasts-sombre-test.png")));
    }
    void rafraichissement_pendant_fondu()
    {
        Toast toast; toast.show(); toast.afficher(QStringLiteral("Lecture"), Toast::Type::info, QString(), 1000);
        QSignalSpy termine(&toast, &Toast::termine); toast.expirer();
        toast.afficher(QStringLiteral("Lecture"), Toast::Type::info, QString(), 1000);
        QTest::qWait(400); QCOMPARE(termine.count(), 0);
        toast.expirer(); QTRY_COMPARE_WITH_TIMEOUT(termine.count(), 1, 1000);
    }
};
QTEST_MAIN(TestToastLecture)
#include "test_toast_lecture.moc"
