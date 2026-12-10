// ----------------------------------------------------------------------------
// test_calendrier_thermique.cpp
// Rôle : géométrie, texte, clavier et clic du calendrier S10.
// Module : S10 (N-3)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QSignalSpy>
#include <QHelpEvent>
#include <QToolTip>
#include <QDir>
#include <cmath>
#include "core/formatage_montant.h"
#include "ui/theme.h"
#include "ui/widgets/calendrier_thermique.h"

class TestCalendrierThermique : public QObject
{
    Q_OBJECT
    static double luminance(const QColor &couleur)
    {
        const auto canal = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * canal(couleur.redF()) + 0.7152 * canal(couleur.greenF()) + 0.0722 * canal(couleur.blueF());
    }
    static double contraste(const QColor &a, const QColor &b)
    {
        const double x = luminance(a), y = luminance(b);
        return (qMax(x, y) + 0.05) / (qMin(x, y) + 0.05);
    }
private slots:
    void contrastes_sur_fond_clair_et_sombre()
    {
        const Theme::Mode modes[] = {Theme::Mode::Clair, Theme::Mode::Sombre};
        for (Theme::Mode mode : modes) {
            Theme::appliquer(mode);
            const QColor fond(Theme::fondSurface());
            const QColor bord(Theme::bordureInteraction());
            qInfo() << "Contraste contour niveau 0 / fond :" << contraste(bord, fond);
            QVERIFY(contraste(bord, fond) >= 3.0);
            for (int niveau = 1; niveau <= 4; ++niveau) {
                const double ratio = contraste(CalendrierThermique::couleur_niveau(niveau), fond);
                qInfo() << "Contraste niveau" << niveau << "/ fond :" << ratio;
                QVERIFY(ratio >= 3.0);
            }
        }
        Theme::appliquer(Theme::Mode::Clair);
    }
    void calendrier_jours_infobulle_et_clic()
    {
        Theme::appliquer(Theme::Mode::Clair);
        CalendrierThermique widget;
        widget.resize(1100, 160);
        DepenseJour jour; jour.date = QDate(2026,11,12); jour.montant = 8500; jour.nombre = 3;
        widget.definir_donnees(QDate(2026,11,30), QList<DepenseJour>() << jour);
        QCOMPARE(widget.debut(), QDate(2025,12,1));
        QCOMPARE(widget.fin(), QDate(2026,11,30));
        QVERIFY(widget.texte_jour(jour.date).contains(QStringLiteral("3 opération")));
        QVERIFY(widget.texte_jour(jour.date).contains(QStringLiteral("FCFA")));
        QCOMPARE(widget.niveau_jour(QDate(2026,11,13)), 0);
        QCOMPARE(widget.niveau_jour(jour.date), 1);
        widget.show(); QTest::qWait(30);
        const QRect rectangle = widget.rectangle_jour(jour.date);
        QVERIFY(widget.rect().contains(rectangle));
        QSignalSpy espion(&widget, &CalendrierThermique::jour_choisi);
        QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, rectangle.center());
        QCOMPARE(espion.count(), 1); QCOMPARE(espion.takeFirst().at(0).toDate(), jour.date);
        QTest::keyClick(&widget, Qt::Key_Right);
        QCOMPARE(widget.selection(), jour.date.addDays(7));
        QTest::keyClick(&widget, Qt::Key_Return);
        QCOMPARE(espion.count(), 1); QCOMPARE(espion.takeFirst().at(0).toDate(), jour.date.addDays(7));
        QVERIFY(!widget.accessibleDescription().isEmpty());
        Theme::appliquer(Theme::Mode::Sombre); widget.repaint();
        QVERIFY(!widget.grab().isNull());
        Theme::appliquer(Theme::Mode::Clair);
    }
    void infobulle_immediate_sur_deplacement()
    {
        CalendrierThermique widget; widget.resize(1100,160);
        widget.definir_donnees(QDate(2026,11,30), QList<DepenseJour>());
        widget.show(); QTest::qWait(30);
        const QDate date(2026,11,12); const QPoint point=widget.rectangle_jour(date).center();
        QMouseEvent mouvement(QEvent::MouseMove, point, widget.mapToGlobal(point), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(&widget,&mouvement);
        QCOMPARE(QToolTip::text(),widget.texte_jour(date));
    }
    void navigation_periodes_et_clavier()
    {
        CalendrierThermique widget; widget.resize(850, 160);
        widget.definir_donnees(QDate(2026,11,30), QList<DepenseJour>());
        QCOMPARE(widget.mois_visibles(), 6);
        QCOMPARE(widget.debut_visible(), QDate(2026,6,1));
        widget.periode_precedente();
        QCOMPARE(widget.debut_visible(), QDate(2025,12,1));
        QCOMPARE(widget.fin_visible(), QDate(2026,5,31));
        widget.periode_suivante(); QCOMPARE(widget.fin_visible(), widget.fin());
        widget.resize(1100, 160); QCOMPARE(widget.mois_visibles(), 12);
        QCOMPARE(widget.debut_visible(), widget.debut());
    }
    void infobulle_avant_clic_et_largeur_utilisee()
    {
        CalendrierThermique widget; widget.resize(1440,160);
        DepenseJour jour; jour.date=QDate(2026,11,12); jour.montant=8500; jour.nombre=3;
        widget.definir_donnees(QDate(2026,11,30), QList<DepenseJour>() << jour);
        widget.show(); QTest::qWait(30);
        const QRect r=widget.rectangle_jour(jour.date); QVERIFY(r.width()>12);
        QSignalSpy clic(&widget, &CalendrierThermique::jour_choisi);
        QHelpEvent aide(QEvent::ToolTip,r.center(),widget.mapToGlobal(r.center()));
        QApplication::sendEvent(&widget,&aide);
        QCOMPARE(QToolTip::text(), widget.texte_jour(jour.date));
        QVERIFY(QToolTip::text().contains(formater_montant(8500)));
        QVERIFY(QToolTip::text().contains(QStringLiteral("3 opération")));
        QVERIFY(QToolTip::text().contains(QStringLiteral("novembre")));
        QVERIFY(QToolTip::text().contains(QStringLiteral("Cliquez")));
        QCOMPARE(clic.count(),0);
        const QString dossier=qEnvironmentVariable("CAL_PREUVES");
        if (!dossier.isEmpty()) {
            QDir().mkpath(dossier); bool capture=false;
            for (QWidget *w : QApplication::topLevelWidgets()) {
                if (w->isVisible() && (w->windowFlags() & Qt::WindowType_Mask)==Qt::ToolTip) {
                    capture=w->grab().save(dossier+QStringLiteral("/analyse_tooltip.png")); if(capture) break;
                }
            }
            QVERIFY(capture);
        }
        QToolTip::hideText();
    }
    void tooltip_revenus_depenses_et_jour_sans_operation()
    {
        CalendrierThermique c; c.resize(1100,160);
        DepenseJour jour; jour.date=QDate(2026,11,12); jour.montant=8500; jour.nombre=3; jour.revenus=12000; jour.nombre_revenus=2;
        DepenseJour seul; seul.date=QDate(2026,11,13); seul.revenus=700; seul.nombre_revenus=1;
        c.definir_donnees(QDate(2026,11,30),QList<DepenseJour>() << jour << seul);
        const QString texte=c.texte_jour(jour.date);
        QVERIFY(texte.contains(QStringLiteral("5 opération")));
        QVERIFY(texte.contains(formater_montant(8500))); QVERIFY(texte.contains(formater_montant(12000)));
        QVERIFY(texte.contains(formater_montant(3500))); QVERIFY(texte.contains(QStringLiteral("Flux net")));
        QVERIFY(c.texte_jour(seul.date).contains(formater_montant(700)));
        QCOMPARE(c.niveau_jour(seul.date),0);
        QVERIFY(c.texte_jour(QDate(2026,11,14)).contains(QStringLiteral("Aucune opération")));
    }
    void periode_vide()
    {
        CalendrierThermique widget;
        widget.definir_donnees(QDate(2026,1,1), QList<DepenseJour>());
        QVERIFY(widget.synthese().contains(QStringLiteral("Aucune dépense")));
        QCOMPARE(widget.niveau_jour(QDate(2026,1,1)), 0);
    }
};
QTEST_MAIN(TestCalendrierThermique)
#include "test_calendrier_thermique.moc"
