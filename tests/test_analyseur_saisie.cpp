// ----------------------------------------------------------------------------
// test_analyseur_saisie.cpp
// Rôle : Tests autonomes de l’analyseur pur
// Module : S12 (N-5)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include <QtTest>
#include "core/modele/analyseur_saisie.h"
class TestAnalyseur : public QObject
{
    Q_OBJECT
    QList<Categorie> categories() const {
        QList<Categorie> r; Categorie t; t.id=1; t.nom=QStringLiteral("Transport"); r << t;
        Categorie a; a.id=2; a.nom=QStringLiteral("Alimentation"); r << a;
        Categorie s; s.id=3; s.nom=QStringLiteral("Salaire"); r << s;
        Categorie e; e.id=4; e.nom=QString::fromUtf8("Électricité"); r << e; return r;
    }
private slots:
    void montants_data() {
        QTest::addColumn<QString>("phrase"); QTest::addColumn<qint64>("valeur");
        QTest::newRow("simple") << QStringLiteral("1500") << qint64(1500);
        QTest::newRow("espaces") << QStringLiteral("1 500") << qint64(1500);
        QTest::newRow("point") << QStringLiteral("1.500") << qint64(1500);
        QTest::newRow("k") << QStringLiteral("1,5k") << qint64(1500);
        QTest::newRow("F") << QStringLiteral("250000F") << qint64(250000);
        QTest::newRow("FCFA") << QStringLiteral("250 000 FCFA") << qint64(250000);
        QTest::newRow("fraction nulle") << QStringLiteral("1,00") << qint64(1);
        QTest::newRow("minimum") << QStringLiteral("1") << qint64(1);
        QTest::newRow("k entier") << QStringLiteral("2k") << qint64(2000);
        QTest::newRow("k fraction") << QStringLiteral("0,001k") << qint64(1);
        QTest::newRow("maximum") << QStringLiteral("9223372036854775807") << qint64(9223372036854775807LL);
    }
    void montants() { QFETCH(QString, phrase); QFETCH(qint64, valeur); auto r=AnalyseurSaisie::analyser(phrase,categories(),QDate(2026,11,30)); QVERIFY(r.montant_present); QCOMPARE(r.montant,valeur); }
    void dates_data() {
        QTest::addColumn<QString>("phrase"); QTest::addColumn<QDate>("date");
        QTest::newRow("hier") << QStringLiteral("hier") << QDate(2026,11,29);
        QTest::newRow("aujourd'hui") << QStringLiteral("aujourd'hui") << QDate(2026,11,30);
        QTest::newRow("avant-hier") << QStringLiteral("avant-hier") << QDate(2026,11,28);
        QTest::newRow("lundi écoulé") << QStringLiteral("lundi") << QDate(2026,11,23);
        QTest::newRow("mardi écoulé") << QStringLiteral("mardi") << QDate(2026,11,24);
        QTest::newRow("le 25") << QStringLiteral("le 25") << QDate(2026,11,25);
        QTest::newRow("le 31 précédent") << QStringLiteral("le 31") << QDate(2026,10,31);
        QTest::newRow("jour mois") << QStringLiteral("25/11") << QDate(2026,11,25);
        QTest::newRow("jour mois an") << QStringLiteral("25/11/2026") << QDate(2026,11,25);
        QTest::newRow("futur") << QStringLiteral("01/12/2026") << QDate(2026,12,1);
    }
    void dates() { QFETCH(QString, phrase); QFETCH(QDate, date); auto r=AnalyseurSaisie::analyser(QStringLiteral("1500 ")+phrase,categories(),QDate(2026,11,30)); QCOMPARE(r.date,date); if(date>QDate(2026,11,30)) QVERIFY(r.messages.join(" ").contains(QStringLiteral("future"))); }
    void invalides_data() {
        QTest::addColumn<QString>("phrase");
        QTest::newRow("zéro") << QStringLiteral("0");
        QTest::newRow("négatif") << QStringLiteral("-1500");
        QTest::newRow("k negatif inférieur à un") << QStringLiteral("-0,5k");
        QTest::newRow("débordement") << QStringLiteral("9999999999999999999999999");
        QTest::newRow("deux montants") << QStringLiteral("1500 2000 courses");
        QTest::newRow("vide") << QString();
        QTest::newRow("bonjour") << QStringLiteral("bonjour");
        QTest::newRow("fraction FCFA") << QStringLiteral("1,5");
        QTest::newRow("fraction k non entière") << QStringLiteral("1,0001k");
    }
    void invalides() { QFETCH(QString, phrase); auto r=AnalyseurSaisie::analyser(phrase,categories(),QDate(2026,11,30)); QVERIFY(!r.montant_present); QVERIFY(!r.messages.isEmpty()); if(phrase.startsWith("1500 2000")) QCOMPARE(r.montants_detectes.size(),2); }
    void categories_et_types_data() {
        QTest::addColumn<QString>("phrase"); QTest::addColumn<int>("cat"); QTest::addColumn<bool>("revenu");
        QTest::newRow("taxi") << QStringLiteral("taxi 1500 hier") << 1 << false;
        QTest::newRow("bus") << QStringLiteral("bus 100") << 1 << false;
        QTest::newRow("courses") << QStringLiteral("courses 100") << 2 << false;
        QTest::newRow("salaire") << QStringLiteral("salaire 100") << 3 << true;
        QTest::newRow("revenu") << QStringLiteral("revenu 100") << 0 << true;
        QTest::newRow("prime") << QStringLiteral("prime 100") << 0 << true;
        QTest::newRow("remboursement") << QStringLiteral("remboursement 100") << 0 << true;
        QTest::newRow("accent casse") << QStringLiteral("ELECTRICITE 100") << 4 << false;
        QTest::newRow("inconnu") << QStringLiteral("essence 100") << 0 << false;
        QTest::newRow("deux catégories") << QStringLiteral("taxi courses 100") << 0 << false;
    }
    void categories_et_types() { QFETCH(QString, phrase); QFETCH(int, cat); QFETCH(bool, revenu); auto r=AnalyseurSaisie::analyser(phrase,categories(),QDate(2026,11,30)); QCOMPARE(r.categorie_id,cat); QCOMPARE(r.type==TypeTransaction::revenu,revenu); if(phrase.startsWith("taxi 1500")) QVERIFY(r.mots_restants.isEmpty()); if(phrase.startsWith("essence")) QCOMPARE(r.mots_restants,QStringLiteral("essence")); }
    void dates_ambigues() { auto r=AnalyseurSaisie::analyser(QStringLiteral("1500 hier lundi"),categories(),QDate(2026,11,30)); QVERIFY(!r.date.isValid()); QCOMPARE(r.dates_detectees.size(),2); QVERIFY(!r.messages.isEmpty()); }
    void date_invalide() { auto r=AnalyseurSaisie::analyser(QStringLiteral("1500 31/02/2026"),categories(),QDate(2026,11,30)); QVERIFY(!r.date.isValid()); QVERIFY(r.date_mentionnee); }
    void sans_categories() { auto r=AnalyseurSaisie::analyser(QStringLiteral("taxi 1500"),{},QDate(2026,11,30)); QCOMPARE(r.categorie_id,0); QCOMPARE(r.mots_restants,QStringLiteral("taxi")); }
    void long_texte() { QString p=QStringLiteral("1500 ")+QString(205,QLatin1Char('x')); auto r=AnalyseurSaisie::analyser(p,categories(),QDate(2026,11,30)); QVERIFY(r.texte_trop_long); QCOMPARE(r.montant,qint64(1500)); QCOMPARE(r.mots_restants,QString(205,QLatin1Char('x'))); }
};
QTEST_MAIN(TestAnalyseur)
#include "test_analyseur_saisie.moc"
