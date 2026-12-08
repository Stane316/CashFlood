// ----------------------------------------------------------------------------
// test_icones.cpp
// Rôle    : cas de test du module d'icônes (Lot 1, sprint 02 : D-1).
// Auteur  : Stane   Date : 09/12/2026
// Remarque: quatre choses seulement, et ce sont celles de la fiche : les icônes
//           se rendent, aucune ne manque dans la ressource, l'état désactivé
//           DIFFÈRE de l'état normal, et une icône posée suit le changement de
//           thème. Le jugement esthétique (« les pictogrammes se ressemblent-ils ? »)
//           reste la recette visuelle de Stane : aucun programme ne le remplace.
//           Ce fichier vit dans son propre projet (tests_icones.pro) parce que
//           tests_ui.pro porte un QTEST_MAIN : un exécutable, une classe.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QApplication>
#include <QColor>
#include <QFile>
#include <QImage>
#include <QPixmap>
#include <QPushButton>

#include "ui/composants.h"
#include "ui/icones.h"
#include "ui/theme.h"

namespace
{
double canal_linearise(int valeur)
{
    const double v = valeur / 255.0;
    return (v <= 0.03928) ? (v / 12.92) : std::pow((v + 0.055) / 1.055, 2.4);
}

double luminance(const QColor &couleur)
{
    return 0.2126 * canal_linearise(couleur.red())
         + 0.7152 * canal_linearise(couleur.green())
         + 0.0722 * canal_linearise(couleur.blue());
}

double contraste(const QColor &a, const QColor &b)
{
    const double la = luminance(a);
    const double lb = luminance(b);
    return (qMax(la, lb) + 0.05) / (qMin(la, lb) + 0.05);
}

// Un pixmap d'icône est fait de pixels transparents et de pixels de la couleur du
// trait. `porte_la_couleur` répond : « cette image est-elle peinte de cette
// teinte ? ». C'est la question utile — un pixmap peut être non nul (le fond
// transparent existe) et pourtant ne rien dessiner.
//
// Méthode : moyenne des pixels visibles, pondérée par l'alpha. À 16 px le trait
// du produit fait 1,07 pixel, donc l'anticrénelage ne laisse presque aucun pixel
// PLEINEMENT de la couleur voulue ; en revanche il ne change que l'alpha, jamais
// la teinte. La moyenne pondérée rend donc la couleur du trait, et la tolérance
// de 24 par canal absorbe le résidu. Blanc (255) contre gris #575f6b (87) est à
// 168 d'écart : ce que le test doit distinguer reste distinct.
QColor couleur_moyenne(const QPixmap &image)
{
    const QImage vue = image.toImage().convertToFormat(QImage::Format_ARGB32);
    double poids = 0.0;
    double rouge = 0.0;
    double vert = 0.0;
    double bleu = 0.0;
    for (int y = 0; y < vue.height(); ++y) {
        for (int x = 0; x < vue.width(); ++x) {
            const QColor pixel = QColor::fromRgba(vue.pixel(x, y));
            const int alpha = pixel.alpha();
            if (alpha < 8) {
                continue;
            }
            poids += alpha;
            rouge += double(pixel.red()) * alpha;
            vert += double(pixel.green()) * alpha;
            bleu += double(pixel.blue()) * alpha;
        }
    }
    if (poids <= 0.0) {
        return QColor();   // rien de visible
    }
    return QColor(qRound(rouge / poids), qRound(vert / poids), qRound(bleu / poids));
}

bool porte_la_couleur(const QPixmap &image, const QColor &couleur, int tolerance = 24)
{
    const QColor mesuree = couleur_moyenne(image);
    if (!mesuree.isValid()) {
        return false;
    }
    return qAbs(mesuree.red() - couleur.red()) <= tolerance
        && qAbs(mesuree.green() - couleur.green()) <= tolerance
        && qAbs(mesuree.blue() - couleur.blue()) <= tolerance;
}

// Une icone rognee touche le bord de son cadre : c'est le defaut trouve a la
// capture du 09/12/2026 (des SVG rendus deux fois trop grands, un « plus » reduit
// a un coin). Aucun trace Lucide n'atteint le bord : la grille de 24 laisse une
// marge, et le viewBox est respecte.
bool encre_sur_le_bord(const QPixmap &image)
{
    const QImage vue = image.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int x = 0; x < vue.width(); ++x) {
        if (QColor::fromRgba(vue.pixel(x, 0)).alpha() >= 40
            || QColor::fromRgba(vue.pixel(x, vue.height() - 1)).alpha() >= 40) {
            return true;
        }
    }
    for (int y = 0; y < vue.height(); ++y) {
        if (QColor::fromRgba(vue.pixel(0, y)).alpha() >= 40
            || QColor::fromRgba(vue.pixel(vue.width() - 1, y)).alpha() >= 40) {
            return true;
        }
    }
    return false;
}

int pixels_opaques(const QPixmap &image)
{
    const QImage vue = image.toImage().convertToFormat(QImage::Format_ARGB32);
    int compte = 0;
    for (int y = 0; y < vue.height(); ++y) {
        for (int x = 0; x < vue.width(); ++x) {
            if (QColor::fromRgba(vue.pixel(x, y)).alpha() >= 40) {
                ++compte;
            }
        }
    }
    return compte;
}
} // namespace

class TestIcones : public QObject
{
    Q_OBJECT

private slots:
    // Le thème est global : on le rend toujours à son mode par défaut.
    void cleanup()
    {
        Theme::appliquer(Theme::Mode::Clair);
    }

    // -----------------------------------------------------------------------
    // Critère 1 : les 34 icônes se rendent.
    // -----------------------------------------------------------------------
    void le_module_annonce_les_icones_attendues()
    {
        // 36 depuis le 10/12 : les 34 du sprint 02 + le soleil et la lune de la bascule
        // clair / sombre (BO-4). Le compte est ecrit ici pour qu'un ajout d'icone se voie.
        QCOMPARE(Icones::toutes().size(), 36);
        // Aucun doublon : deux noms sur le même fichier donneraient 34 entrées
        // mais 33 images, et personne ne le verrait.
        QSet<QString> fichiers;
        for (Icones::Nom nom : Icones::toutes()) {
            QVERIFY2(!Icones::nom(nom).isEmpty(),
                     qPrintable(QStringLiteral("icône sans nom interne : %1")
                                    .arg(int(nom))));
            fichiers.insert(Icones::nom(nom));
        }
        QCOMPARE(fichiers.size(), 36);
    }

    void aucune_icone_ne_manque_dans_la_ressource()
    {
        // Ce cas est le garde-fou du .qrc : une icône oubliée dans le fichier de
        // ressources compile sans rien dire et rend un carré vide à l'écran.
        for (Icones::Nom nom : Icones::toutes()) {
            const QString chemin = Icones::fichier(nom);
            QVERIFY2(!chemin.isEmpty(), qPrintable(QStringLiteral("chemin vide pour %1")
                                                       .arg(Icones::nom(nom))));
            QVERIFY2(QFile::exists(chemin),
                     qPrintable(QStringLiteral("fichier absent de la ressource : %1").arg(chemin)));
        }
    }

    void toutes_les_icones_se_rendent_en_16_et_en_20()
    {
        const QColor encre = QColor(Theme::textePrincipal());
        for (Icones::Nom nom : Icones::toutes()) {
            for (int taille : {16, 20}) {
                const QPixmap image = Icones::pixmap(nom, taille, encre);
                QVERIFY2(!image.isNull(),
                         qPrintable(QStringLiteral("%1 : pixmap nul à %2 px")
                                        .arg(Icones::nom(nom)).arg(taille)));
                // Deux fois la résolution demandée : c'est ce qui rend l'icône nette
                // à 125 % et 150 % (D-ICONES).
                QCOMPARE(image.devicePixelRatio(), 2.0);
                QVERIFY2(pixels_opaques(image) > 0,
                         qPrintable(QStringLiteral("%1 : rien n'est dessiné à %2 px")
                                        .arg(Icones::nom(nom)).arg(taille)));
                QVERIFY2(porte_la_couleur(image, encre),
                         qPrintable(QStringLiteral("%1 : le trait n'a pas la couleur demandée "
                                                   "(%2)").arg(Icones::nom(nom), encre.name())));
                QVERIFY2(!encre_sur_le_bord(image),
                         qPrintable(QStringLiteral("%1 : l'icône touche le bord de son cadre, "
                                                   "elle est rognée").arg(Icones::nom(nom))));
            }
        }
    }

    void un_qicon_rend_la_taille_demandee()
    {
        // Defaut trouve sur la page reelle du 09/12/2026 : un moteur qui rendait
        // 32 px pour une demande de 16 faisait croire a Qt que l'icone mesurait
        // 32 ; la place du texte diminuait d'autant et les boutons affichaient
        // « Supprimer » en « Supprime ». Ce cas verrouille le contrat.
        const QIcon icone = Icones::icone_bouton(Icones::Nom::Supprimer, 16,
                                                 QColor(Theme::textePrincipal()),
                                                 QColor(Theme::texteSecondaire()));
        QCOMPARE(icone.actualSize(QSize(16, 16)), QSize(16, 16));
        QCOMPARE(icone.pixmap(16).size(), QSize(16, 16));
        QCOMPARE(icone.pixmap(16).devicePixelRatio(), 1.0);

        const QIcon duo = Icones::deux_etats(Icones::Nom::Transactions, 20,
                                              QColor(Theme::textePrincipal()),
                                              QColor(Theme::accent()));
        QCOMPARE(duo.actualSize(QSize(20, 20)), QSize(20, 20));
        QCOMPARE(duo.pixmap(20).size(), QSize(20, 20));
    }

    // -----------------------------------------------------------------------
    // Critère 2 : l'état désactivé diffère de l'état normal.
    // -----------------------------------------------------------------------
    void l_icone_desactivee_differe_de_l_icone_normale()
    {
        const QColor normale(Theme::texteSurFondPlein());
        const QColor desactivee(Theme::texteSecondaire());

        for (Icones::Nom nom : {Icones::Nom::Supprimer, Icones::Nom::Ajouter,
                                Icones::Nom::Modifier, Icones::Nom::Exporter}) {
            const QIcon icone = Icones::icone_bouton(nom, 16, normale, desactivee);
            const QImage actif = icone.pixmap(16, QIcon::Normal).toImage();
            const QImage eteint = icone.pixmap(16, QIcon::Disabled).toImage();

            QVERIFY2(actif != eteint,
                     qPrintable(QStringLiteral("%1 : l'icône désactivée est identique à "
                                               "l'icône normale").arg(Icones::nom(nom))));
            QVERIFY2(porte_la_couleur(icone.pixmap(16, QIcon::Normal), normale),
                     qPrintable(QStringLiteral("%1 : l'état actif n'a pas la couleur normale")
                                    .arg(Icones::nom(nom))));
            QVERIFY2(porte_la_couleur(icone.pixmap(16, QIcon::Disabled), desactivee),
                     qPrintable(QStringLiteral("%1 : l'état désactivé n'a pas la couleur "
                                               "désactivée").arg(Icones::nom(nom))));
        }
    }

    // Le cas qui compte pour l'utilisateur : un bouton « Supprimer » désactivé
    // garde une icône LISIBLE, c'est-à-dire à 3:1 au moins sur son propre fond.
    void un_bouton_desactive_garde_une_icone_lisible()
    {
        Theme::appliquer(Theme::Mode::Clair);

        QPushButton bouton(QStringLiteral("Supprimer"));
        Composants::habiller_bouton(&bouton, Composants::Variante::Danger,
                                    Icones::Nom::Supprimer);
        bouton.setEnabled(false);

        const QPixmap image = bouton.icon().pixmap(16, QIcon::Disabled);
        QVERIFY(pixels_opaques(image) > 0);

        // Le fond d'un bouton désactivé est celui de la feuille : @fond-application.
        const double mesure = contraste(QColor(Theme::texteSecondaire()),
                                        QColor(Theme::fondApplication()));
        QVERIFY2(mesure >= 3.0,
                 qPrintable(QStringLiteral("icône désactivée : %1:1 (seuil 3:1)")
                                .arg(mesure, 0, 'f', 2)));

        // Et elle n'est PAS de la couleur de l'état actif : c'est le défaut corrigé.
        QVERIFY(image.toImage() != bouton.icon().pixmap(16, QIcon::Normal).toImage());
    }

    void habiller_bouton_transmet_la_couleur_desactivee()
    {
        QPushButton bouton(QStringLiteral("Ajouter"));
        Composants::habiller_bouton(&bouton, Composants::Variante::Principal,
                                    Icones::Nom::Ajouter);
        QVERIFY(porte_la_couleur(bouton.icon().pixmap(16, QIcon::Normal),
                                 QColor(Theme::texteSurFondPlein())));
        QVERIFY(porte_la_couleur(bouton.icon().pixmap(16, QIcon::Disabled),
                                 QColor(Theme::texteSecondaire())));
    }

    // -----------------------------------------------------------------------
    // Critère 3 : l'icône suit le changement de thème.
    // -----------------------------------------------------------------------
    void l_icone_suit_le_changement_de_theme()
    {
        // 1. Une icône construite en clair porte l'encre claire.
        Theme::appliquer(Theme::Mode::Clair);
        const QColor encre_claire(Theme::textePrincipal());
        const QPixmap en_clair = Icones::pixmap(Icones::Nom::Supprimer, 16, encre_claire);
        QVERIFY(porte_la_couleur(en_clair, encre_claire));

        // 2. Un changement de thème vide le cache : la même demande rend une icône
        //    de la NOUVELLE couleur. Sans ce vidage, on rendrait un pixmap périmé.
        Theme::appliquer(Theme::Mode::Sombre);
        const QColor encre_sombre(Theme::textePrincipal());
        QVERIFY(encre_sombre != encre_claire);
        const QPixmap en_sombre = Icones::pixmap(Icones::Nom::Supprimer, 16, encre_sombre);
        QVERIFY2(porte_la_couleur(en_sombre, encre_sombre),
                 "après le changement de thème, l'icône garde l'ancienne couleur");

        // 3. Et une icône DÉJÀ POSÉE sur un bouton est refaite : c'est le rôle du
        //    suivi de composants.cpp (une icône ne se repeint pas toute seule).
        QPushButton bouton(QStringLiteral("Supprimer"));
        Theme::appliquer(Theme::Mode::Clair);
        Composants::habiller_bouton(&bouton, Composants::Variante::Secondaire,
                                    Icones::Nom::Supprimer);
        const QImage avant = bouton.icon().pixmap(16, QIcon::Normal).toImage();

        Theme::appliquer(Theme::Mode::Sombre);
        const QImage apres = bouton.icon().pixmap(16, QIcon::Normal).toImage();

        QVERIFY2(avant != apres,
                 "le bouton garde l'icône de l'ancien thème : le suivi ne l'a pas refaite");
        QVERIFY(porte_la_couleur(bouton.icon().pixmap(16, QIcon::Normal),
                                 QColor(Theme::textePrincipal())));
    }

    // -----------------------------------------------------------------------
    // Le socle de 01 doit rester intact : une variante sans icône n'en pose pas,
    // et un bouton détruit ne fait pas planter le rafraîchissement.
    // -----------------------------------------------------------------------
    void un_bouton_detruit_ne_fait_pas_planter_le_rafraichissement()
    {
        {
            auto *ephemere = new QPushButton(QStringLiteral("Éphémère"));
            Composants::habiller_bouton(ephemere, Composants::Variante::Secondaire,
                                        Icones::Nom::Modifier);
            delete ephemere;   // le dialogue se ferme : le bouton disparaît
        }
        // Le signal est reçu par un objet statique ; un pointeur nu planterait ici.
        Theme::appliquer(Theme::Mode::Sombre);
        Theme::appliquer(Theme::Mode::Clair);
        QVERIFY(true); // être arrivé ici EST le résultat
    }

    void un_bouton_sans_icone_n_en_recoit_pas()
    {
        QPushButton bouton(QStringLiteral("Sans icône"));
        Composants::habiller_bouton(&bouton, Composants::Variante::Secondaire);
        QVERIFY(bouton.icon().isNull());
    }
};

QTEST_MAIN(TestIcones)
#include "test_icones.moc"
