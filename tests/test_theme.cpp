// ----------------------------------------------------------------------------
// test_theme.cpp
// Rôle    : cas de test du socle de thème (Lot 1, sprint 01 : D-0, D-VARIANTES).
// Auteur  : Stane   Date : 09/12/2026
// Remarque: ces cas ne jugent pas « de belles couleurs » — ce jugement-là est la recette
//           visuelle de Stane, et aucun programme ne la remplace. Ils vérifient ce qu'un
//           ordinateur PEUT prouver : les contrastes WCAG, l'unicité de la source des
//           couleurs, la présence réelle des variantes dans la feuille globale, et le fait
//           qu'un changement de thème soit annoncé une fois et change vraiment les valeurs.
// ----------------------------------------------------------------------------
#include <QtTest>
#include <QApplication>
#include <QColor>
#include <QDir>
#include <QImage>
#include <QSignalSpy>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QStyle>
#include <QTextStream>

#include <cmath>

#include "ui/palette.h"
#include "ui/theme.h"
#include "ui/widgets/interrupteur_theme.h"

namespace
{
// ---------------------------------------------------------------------------
// WCAG 2.1 : luminance relative (formule exacte de la recommandation, pas une
// approximation) et rapport de contraste entre deux teintes.
// ---------------------------------------------------------------------------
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

// Rapport de contraste : (L1 + 0,05) / (L2 + 0,05), L1 = la plus claire des deux.
double contraste(const QString &teinte_a, const QString &teinte_b)
{
    const QColor a(teinte_a);
    const QColor b(teinte_b);
    if (!a.isValid() || !b.isValid()) {
        return 0.0; // une teinte illisible ne peut pas passer un seuil
    }
    const double la = luminance(a);
    const double lb = luminance(b);
    return (qMax(la, lb) + 0.05) / (qMin(la, lb) + 0.05);
}

// Les deux palettes, nommées, pour les cas qui doivent passer dans les deux modes.
struct Jeu
{
    QString nom;
    Theme::Palette palette;
};

QVector<Jeu> les_deux_jeux()
{
    QVector<Jeu> jeux;
    jeux.append({QStringLiteral("clair"), Theme::Palette::claire()});
    jeux.append({QStringLiteral("sombre"), Theme::Palette::sombre()});
    return jeux;
}
} // namespace

class TestTheme : public QObject
{
    Q_OBJECT

private slots:
    // Le thème est un état GLOBAL : un cas qui passe en sombre laisserait les suivants en
    // sombre. On rend toujours le produit à son mode par défaut.
    void cleanup()
    {
        Theme::appliquer(Theme::Mode::Clair);
    }

    // -----------------------------------------------------------------------
    // D-0 : une seule source de couleurs.
    // -----------------------------------------------------------------------
    // Aucun rôle vide, toutes les teintes sont des couleurs valides. Un rôle vide passerait
    // silencieusement dans la feuille (« color: ; ») et Qt ignorerait la déclaration.
    void tous_les_roles_sont_renseignes_et_valides()
    {
        for (const Jeu &jeu : les_deux_jeux()) {
            const Theme::Palette &p = jeu.palette;
            const QVector<QPair<QString, QString>> roles = {
                {QStringLiteral("fond_application"), p.fond_application},
                {QStringLiteral("fond_surface"), p.fond_surface},
                {QStringLiteral("fond_laterale"), p.fond_laterale},
                {QStringLiteral("fond_laterale_survol"), p.fond_laterale_survol},
                {QStringLiteral("texte_principal"), p.texte_principal},
                {QStringLiteral("texte_secondaire"), p.texte_secondaire},
                {QStringLiteral("texte_sur_laterale"), p.texte_sur_laterale},
                {QStringLiteral("texte_sur_laterale_faible"), p.texte_sur_laterale_faible},
                {QStringLiteral("texte_sur_laterale_eteint"), p.texte_sur_laterale_eteint},
                {QStringLiteral("texte_sur_fond_plein"), p.texte_sur_fond_plein},
                {QStringLiteral("accent"), p.accent},
                {QStringLiteral("accent_texte"), p.accent_texte},
                {QStringLiteral("accent_clair"), p.accent_clair},
                {QStringLiteral("accent_survol"), p.accent_survol},
                {QStringLiteral("selection"), p.selection},
                {QStringLiteral("positif"), p.positif},
                {QStringLiteral("negatif"), p.negatif},
                {QStringLiteral("avertissement"), p.avertissement},
                {QStringLiteral("alerte"), p.alerte},
                {QStringLiteral("ombre"), p.ombre},
                {QStringLiteral("reflet"), p.reflet},
                {QStringLiteral("tuile_haut"), p.tuile_haut},
                {QStringLiteral("tuile_bas"), p.tuile_bas},
                {QStringLiteral("bordure"), p.bordure},
                {QStringLiteral("bordure_interaction"), p.bordure_interaction}
            };

            for (const QPair<QString, QString> &role : roles) {
                QVERIFY2(!role.second.isEmpty(),
                         qPrintable(QStringLiteral("%1 : role %2 vide")
                                        .arg(jeu.nom, role.first)));
                QVERIFY2(QColor(role.second).isValid(),
                         qPrintable(QStringLiteral("%1 : role %2 invalide (%3)")
                                        .arg(jeu.nom, role.first, role.second)));
            }
        }
    }

    // Le clair ne change pas : ce sont les teintes du produit telles qu'elles étaient avant
    // la refonte. Ce cas est le garde-fou du critère « aucun pixel modifié en mode clair » :
    // si quelqu'un retouche une teinte claire par distraction, il échoue ici et le dit.
    void le_jeu_clair_reprend_les_teintes_du_produit()
    {
        const Theme::Palette clair = Theme::Palette::claire();
        QCOMPARE(clair.fond_application, QStringLiteral("#f4f6fb"));
        QCOMPARE(clair.fond_surface, QStringLiteral("#ffffff"));
        QCOMPARE(clair.fond_laterale, QStringLiteral("#151a23"));
        QCOMPARE(clair.texte_principal, QStringLiteral("#111827"));
        QCOMPARE(clair.texte_secondaire, QStringLiteral("#575f6b"));
        QCOMPARE(clair.accent, QStringLiteral("#4f46e5"));
        QCOMPARE(clair.positif, QStringLiteral("#047857"));
        QCOMPARE(clair.negatif, QStringLiteral("#b91c1c"));
        QCOMPARE(clair.avertissement, QStringLiteral("#92400e"));
        QCOMPARE(clair.texte_sur_fond_plein, QStringLiteral("#ffffff"));
        // La peinture du dock : ces quatre valeurs remplacent des QColor(24,24,27,…) et des
        // #ffffff écrits en dur dans dock.cpp. Identiques au pixel près en mode clair.
        QCOMPARE(clair.ombre, QStringLiteral("#18181b"));
        QCOMPARE(clair.reflet, QStringLiteral("#ffffff"));
        QCOMPARE(clair.tuile_haut, QStringLiteral("#ffffff"));
        QCOMPARE(clair.tuile_bas, QStringLiteral("#f6f6f8"));
    }

    // Le sombre n'est pas le clair : une palette « sombre » identique au clair passerait
    // tous les autres cas sans rien changer à l'écran.
    void le_jeu_sombre_est_reellement_sombre()
    {
        const Theme::Palette sombre = Theme::Palette::sombre();
        QVERIFY(contraste(sombre.fond_application, QStringLiteral("#000000")) < 1.5);
        QVERIFY(contraste(sombre.texte_principal, sombre.fond_application) > 10.0);
        QVERIFY(sombre.accent != Theme::Palette::claire().accent);
        QVERIFY(sombre.texte_sur_laterale != Theme::Palette::claire().texte_sur_laterale);
    }

    // -----------------------------------------------------------------------
    // D-0 : les contrastes (WCAG 1.4.3 pour le texte, 1.4.11 pour le reste).
    // -----------------------------------------------------------------------
    void les_textes_atteignent_le_seuil_de_4_5_pour_1()
    {
        // Le seuil AA du texte courant. Les paires sont celles que la feuille de style
        // emploie réellement : fond de l'application, surface des cartes, barre latérale.
        for (const Jeu &jeu : les_deux_jeux()) {
            const Theme::Palette &p = jeu.palette;
            const QVector<QPair<QString, QPair<QString, QString>>> paires = {
                {QStringLiteral("principal sur fond d'application"),
                 {p.texte_principal, p.fond_application}},
                {QStringLiteral("principal sur surface"),
                 {p.texte_principal, p.fond_surface}},
                {QStringLiteral("secondaire sur fond d'application"),
                 {p.texte_secondaire, p.fond_application}},
                {QStringLiteral("secondaire sur surface"),
                 {p.texte_secondaire, p.fond_surface}},
                {QStringLiteral("texte de la barre latérale"),
                 {p.texte_sur_laterale, p.fond_laterale}},
                {QStringLiteral("texte faible de la barre latérale"),
                 {p.texte_sur_laterale_faible, p.fond_laterale}},
                {QStringLiteral("texte éteint de la barre latérale"),
                 {p.texte_sur_laterale_eteint, p.fond_laterale}},
                {QStringLiteral("accent en texte sur surface"),
                 {p.accent_texte, p.fond_surface}},
                {QStringLiteral("texte plein sur l'accent"),
                 {p.texte_sur_fond_plein, p.accent}},
                {QStringLiteral("texte plein sur le rouge du bouton danger"),
                 {p.texte_sur_fond_plein, p.negatif_plein}},
                {QStringLiteral("positif en texte sur surface"),
                 {p.positif, p.fond_surface}},
                {QStringLiteral("négatif en texte sur surface"),
                 {p.negatif, p.fond_surface}},
                {QStringLiteral("avertissement en texte sur surface"),
                 {p.avertissement, p.fond_surface}}
            };

            for (const QPair<QString, QPair<QString, QString>> &paire : paires) {
                const double mesure = contraste(paire.second.first, paire.second.second);
                QVERIFY2(mesure >= 4.5,
                         qPrintable(QStringLiteral("%1, %2 : %3:1 (seuil 4,5:1) — %4 sur %5")
                                        .arg(jeu.nom, paire.first)
                                        .arg(mesure, 0, 'f', 2)
                                        .arg(paire.second.first, paire.second.second)));
            }
        }
    }

    void les_elements_non_textuels_atteignent_le_seuil_de_3_pour_1()
    {
        // WCAG 1.4.11 : un contour, une case, une barre de progression doit se distinguer de
        // ce qui l'entoure à 3:1. C'est ce qui a fait passer `bordure_interaction` du sombre
        // de #4a5260 à #636d7c : la première version ne tenait pas le seuil.
        for (const Jeu &jeu : les_deux_jeux()) {
            const Theme::Palette &p = jeu.palette;
            const QVector<QPair<QString, QPair<QString, QString>>> paires = {
                {QStringLiteral("contour interactif sur fond d'application"),
                 {p.bordure_interaction, p.fond_application}},
                {QStringLiteral("contour interactif sur surface"),
                 {p.bordure_interaction, p.fond_surface}},
                {QStringLiteral("accent sur fond d'application"),
                 {p.accent, p.fond_application}},
                {QStringLiteral("accent sur surface"),
                 {p.accent, p.fond_surface}},
                {QStringLiteral("remplissage positif de barre sur surface"),
                 {p.positif, p.fond_surface}},
                {QStringLiteral("remplissage d'alerte de barre sur surface"),
                 {p.avertissement, p.fond_surface}},
                {QStringLiteral("bouton danger sur fond d'application"),
                 {p.negatif_plein, p.fond_application}}
            };

            for (const QPair<QString, QPair<QString, QString>> &paire : paires) {
                const double mesure = contraste(paire.second.first, paire.second.second);
                QVERIFY2(mesure >= 3.0,
                         qPrintable(QStringLiteral("%1, %2 : %3:1 (seuil 3:1) — %4 sur %5")
                                        .arg(jeu.nom, paire.first)
                                        .arg(mesure, 0, 'f', 2)
                                        .arg(paire.second.first, paire.second.second)));
            }
        }
    }

    // -----------------------------------------------------------------------
    // D-VARIANTES : la feuille globale sert les variantes, aucune feuille locale.
    // -----------------------------------------------------------------------
    void la_feuille_ne_contient_aucun_jeton_non_substitue()
    {
        // Les jetons (@accent, @texte-principal, …) sont remplacés par substituer_jetons().
        // Un jeton mal orthographié resterait tel quel : Qt ignorerait la déclaration, la
        // couleur retomberait sur l'héritage et PERSONNE ne le verrait à la compilation.
        const QString feuille = Theme::feuille_de_style();
        QVERIFY(feuille.size() > 2000); // une feuille vide passerait le reste du cas
        QVERIFY2(!feuille.contains(QLatin1Char('@')),
                 qPrintable(QStringLiteral("jeton non substitué autour de : %1")
                                .arg(feuille.mid(qMax(0, feuille.indexOf(QLatin1Char('@')) - 60),
                                                 120))));
        QVERIFY(!feuille.contains(QStringLiteral("%1")));
    }

    void chaque_variante_demandee_par_le_code_a_une_regle()
    {
        // La liste est écrite à la main, et c'est voulu : elle dit CE QUE LE CODE DEMANDE.
        // Le défaut trouvé avant le sprint 01 était exactement l'inverse — `titrePage` et
        // `sousTitrePage` étaient demandés par dialogue_suppression_compte.cpp et n'avaient
        // aucune règle : la variante ne faisait rien, en silence.
        const QStringList variantes = {
            // Composants (composants.cpp)
            QStringLiteral("boutonPrincipal"),
            QStringLiteral("boutonDanger"),
            QStringLiteral("boutonSecondaire"),
            QStringLiteral("soldeTotal"),
            QStringLiteral("soldePositif"),
            QStringLiteral("soldeNegatif"),
            QStringLiteral("titreSection"),
            QStringLiteral("titrePage"),
            QStringLiteral("sousTitrePage"),
            QStringLiteral("etiquetteSecondaire"),
            QStringLiteral("etiquetteErreur"),
            QStringLiteral("listeCartes"),
            // Messages d'action (QFrame#messageAction)
            QStringLiteral("messageSucces"),
            QStringLiteral("messageAvertissement"),
            QStringLiteral("messageErreur"),
            // Couleurs seules (sprint 01 : remplacent des feuilles locales figées)
            QStringLiteral("textePrincipal"),
            QStringLiteral("couleurPositive"),
            QStringLiteral("couleurNegative"),
            // Barres de progression des budgets
            QStringLiteral("barrePositive"),
            QStringLiteral("barreAvertissement"),
            QStringLiteral("barreDepassee")
        };

        const QString feuille = Theme::feuille_de_style();
        for (const QString &variante : variantes) {
            QVERIFY2(feuille.contains(QStringLiteral("[variante=\"%1\"]").arg(variante)),
                     qPrintable(QStringLiteral("variante sans règle : %1").arg(variante)));
        }
    }

    void appliquer_variante_pose_une_propriete_et_aucune_feuille_locale()
    {
        // C'est le coeur de D-VARIANTES. Une feuille locale (`setStyleSheet`) fige la teinte
        // du moment : le widget garde ses couleurs après un changement de thème. Une
        // propriété, elle, est relue à chaque polissage.
        QWidget parent;
        QLabel etiquette(QStringLiteral("brouillon"), &parent);
        QPushButton bouton(QStringLiteral("Enregistrer"), &parent);
        QProgressBar barre(&parent);

        Theme::appliquer_variante(&etiquette, QStringLiteral("titreSection"));
        Theme::appliquer_variante(&bouton, QStringLiteral("boutonPrincipal"));
        Theme::appliquer_variante(&barre, QStringLiteral("barrePositive"));

        QCOMPARE(etiquette.property("variante").toString(), QStringLiteral("titreSection"));
        QCOMPARE(bouton.property("variante").toString(), QStringLiteral("boutonPrincipal"));
        QCOMPARE(barre.property("variante").toString(), QStringLiteral("barrePositive"));

        QVERIFY2(etiquette.styleSheet().isEmpty(), "une feuille locale a été posée sur le libellé");
        QVERIFY2(bouton.styleSheet().isEmpty(), "une feuille locale a été posée sur le bouton");
        QVERIFY2(barre.styleSheet().isEmpty(), "une feuille locale a été posée sur la barre");
    }

    void appliquer_variante_change_bien_de_variante_apres_affichage()
    {
        // Le repolish est indispensable quand la propriété change APRÈS show() : Qt évalue
        // les sélecteurs d'attribut au polissage. Ce cas vérifie que la propriété est bien
        // remplacée — la preuve de l'égalité au pixel est le spike (PREUVES_ET_CAPTURES).
        QWidget parent;
        QLabel reste(QStringLiteral("-120,00 €"), &parent);
        parent.resize(240, 120);
        parent.show();
        QTest::qWait(60);

        Theme::appliquer_variante(&reste, QStringLiteral("textePrincipal"));
        QCOMPARE(reste.property("variante").toString(), QStringLiteral("textePrincipal"));

        Theme::appliquer_variante(&reste, QStringLiteral("couleurNegative"));
        QCOMPARE(reste.property("variante").toString(), QStringLiteral("couleurNegative"));
        QVERIFY(reste.styleSheet().isEmpty());
    }

    void une_variante_inconnue_ne_detruit_rien()
    {
        // Avant le sprint 01, une variante inconnue appelait setStyleSheet("") : le widget
        // perdait toute apparence locale ET la règle attendue ne venait pas. Désormais on
        // pose la propriété sans toucher à la feuille : aucun effet, mais aucun dégât.
        QWidget parent;
        QLabel etiquette(QStringLiteral("x"), &parent);
        Theme::appliquer_variante(&etiquette, QStringLiteral("varianteQuiNExistePas"));

        QCOMPARE(etiquette.property("variante").toString(),
                 QStringLiteral("varianteQuiNExistePas"));
        QVERIFY(etiquette.styleSheet().isEmpty());
        // Et rien ne plante : un pointeur nul est le cas d'un appelant distrait.
        Theme::appliquer_variante(nullptr, QStringLiteral("boutonPrincipal"));
    }

    // -----------------------------------------------------------------------
    // D-0 : le changement de thème.
    // -----------------------------------------------------------------------
    void appliquer_change_les_valeurs_et_revient_a_l_identique()
    {
        Theme::appliquer(Theme::Mode::Clair);
        const Theme::Palette clair = Theme::Palette::claire();
        QCOMPARE(Theme::mode_courant(), Theme::Mode::Clair);
        QCOMPARE(Theme::palette_courante().fond_application, clair.fond_application);

        Theme::appliquer(Theme::Mode::Sombre);
        QCOMPARE(Theme::mode_courant(), Theme::Mode::Sombre);
        QCOMPARE(Theme::palette_courante().fond_application,
                 Theme::Palette::sombre().fond_application);
        QVERIFY(Theme::textePrincipal() != clair.texte_principal);

        // Retour au clair : aucune dérive. Un état global mal réinitialisé se verrait ici.
        Theme::appliquer(Theme::Mode::Clair);
        QCOMPARE(Theme::palette_courante().texte_principal, clair.texte_principal);
        QCOMPARE(Theme::palette_courante().accent, clair.accent);
    }

    void appliquer_annonce_le_changement_une_fois_par_appel()
    {
        // Ceux qui dessinent au QPainter (dock, icônes, graphiques) ne sont pas repeints par
        // la feuille : ils écoutent ce signal. Deux émissions pour un appel repeindraient
        // deux fois ; aucune ne laisserait des îlots à l'ancienne teinte.
        QSignalSpy espion(Theme::notificateur(), &NotificateurTheme::theme_change);
        QVERIFY(espion.isValid());

        Theme::appliquer(Theme::Mode::Sombre);
        QCOMPARE(espion.count(), 1);

        Theme::appliquer(Theme::Mode::Sombre);
        QCOMPARE(espion.count(), 2); // un appel = une annonce, même sans changement de mode

        Theme::appliquer(Theme::Mode::Clair);
        QCOMPARE(espion.count(), 3);
    }

    void la_palette_qt_dit_la_meme_verite_que_la_feuille()
    {
        // La feuille ne couvre pas tout (menus natifs, infobulles, placeholders) : la
        // QPalette est le même choix dit dans l'autre vocabulaire de Qt. Si les deux
        // divergent, le mode sombre laisse des îlots blancs.
        for (const Jeu &jeu : les_deux_jeux()) {
            const QPalette qt = Theme::palette_qt(jeu.palette);
            QCOMPARE(qt.color(QPalette::Window).name(), jeu.palette.fond_application);
            QCOMPARE(qt.color(QPalette::WindowText).name(), jeu.palette.texte_principal);
            QCOMPARE(qt.color(QPalette::Base).name(), jeu.palette.fond_surface);
            QCOMPARE(qt.color(QPalette::Text).name(), jeu.palette.texte_principal);
            QCOMPARE(qt.color(QPalette::Highlight).name(), jeu.palette.accent);
            QCOMPARE(qt.color(QPalette::HighlightedText).name(), jeu.palette.texte_sur_fond_plein);
            QCOMPARE(qt.color(QPalette::PlaceholderText).name(), jeu.palette.texte_secondaire);

            // Un texte désactivé reste lisible : c'est le défaut corrigé sur le bouton
            // principal désactivé (même rôle, autre endroit).
            QVERIFY(contraste(qt.color(QPalette::Disabled, QPalette::ButtonText).name(),
                              jeu.palette.fond_surface) >= 4.5);
        }
    }

    void la_police_du_produit_est_utilisable()
    {
        Theme::appliquer(Theme::Mode::Clair); // on ne dépend pas de l'ordre des cas
        const QFont police = Theme::police_produit();
        QVERIFY2(!police.family().isEmpty(), "police sans famille");
        // La taille n'est PAS figee par le socle : elle reste celle de la plateforme, sinon
        // l'infobulle du dock et les menus natifs changent de taille (mesure du 09/12).
        QCOMPARE(police.pixelSize(), -1);
        QVERIFY2(qApp->font().family() == police.family(),
                 qPrintable(QStringLiteral("la police appliquée est « %1 », la police du "
                                           "produit « %2 » : appliquer() ne l'a pas posée")
                                .arg(qApp->font().family(), police.family())));
    }

    void tous_les_textes_partagent_la_meme_famille()
    {
        // Critere 3 de la fiche, partie qui peut etre prouvee : un libelle cree SANS police
        // explicite, un montant (police posee par le code, chiffres tabulaires) et le texte
        // d'un bouton doivent avoir la MEME famille. La taille, elle, reste celle de la
        // plateforme : la figer changerait l'infobulle du dock (mesure du 09/12), donc c'est
        // une decision de typographie, pas du socle.
        Theme::appliquer(Theme::Mode::Clair);

        QLabel libelle(QStringLiteral("sans police explicite"));
        QFont police_montant = Theme::police_produit();
        police_montant.setPointSize(20);
        QLabel montant(QStringLiteral("16 500 FCFA"));
        montant.setFont(police_montant);
        QPushButton bouton(QStringLiteral("Ajouter"));

        QCOMPARE(libelle.font().family(), Theme::police_produit().family());
        QCOMPARE(montant.font().family(), Theme::police_produit().family());
        QCOMPARE(bouton.font().family(), Theme::police_produit().family());
    }

    // -----------------------------------------------------------------------
    // La regle de fond : aucune couleur hors de palette.cpp.
    // -----------------------------------------------------------------------
    void aucune_couleur_n_est_ecrite_hors_de_la_palette()
    {
        // Ce cas remplace une relecture humaine : il relit les 190 fichiers de src/.
        // Deux exceptions assumées, et elles seules :
        //   - src/ui/palette.cpp       : c'est la source unique, par construction ;
        //   - core/.../palette_categories.cpp : les huit teintes des CATÉGORIES, qui sont
        //     des données (l'utilisateur choisit sa pastille), pas l'identité visuelle.
        const QString racine = QStringLiteral(CASHFLOOD_DIR_SRC);
        QVERIFY2(QDir(racine).exists(), qPrintable(QStringLiteral("sources introuvables : %1")
                                                       .arg(racine)));

        const QRegularExpression teinte_en_dur(QStringLiteral("\"#[0-9a-fA-F]{6}\""));
        const QRegularExpression couleur_construite(
            QStringLiteral("QColor\\s*\\(\\s*[0-9]"));
        const QRegularExpression teinte_nommee(
            QStringLiteral("Qt::(white|black|gray|darkGray|lightGray|red|green|blue)\\b"));

        QStringList coupables;
        QDirIterator it(racine, QStringList() << QStringLiteral("*.cpp") << QStringLiteral("*.h"),
                        QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString chemin = it.next();
            if (chemin.endsWith(QStringLiteral("/ui/palette.cpp"))
                || chemin.endsWith(QStringLiteral("/ui/palette.h"))
                || chemin.endsWith(QStringLiteral("palette_categories.cpp"))) {
                continue;
            }

            QFile fichier(chemin);
            if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
                coupables << QStringLiteral("%1 : illisible").arg(chemin);
                continue;
            }
            QTextStream flux(&fichier);
            flux.setCodec("UTF-8");
            int numero = 0;
            while (!flux.atEnd()) {
                QString ligne = flux.readLine();
                ++numero;
                // Un commentaire qui cite une teinte n'est pas une couleur peinte
                // (« // rgba(24,24,27,0.25) » documente l'ombre d'origine).
                const int debut_commentaire = ligne.indexOf(QStringLiteral("//"));
                if (debut_commentaire >= 0) {
                    ligne = ligne.left(debut_commentaire);
                }
                if (ligne.contains(teinte_en_dur) || ligne.contains(couleur_construite)
                    || ligne.contains(teinte_nommee)) {
                    coupables << QStringLiteral("%1:%2 %3")
                                     .arg(chemin.mid(racine.size()), QString::number(numero),
                                          ligne.trimmed());
                }
            }
        }

        QVERIFY2(coupables.isEmpty(),
                 qPrintable(QStringLiteral("couleur écrite hors de palette.cpp :\n  %1")
                                .arg(coupables.join(QStringLiteral("\n  ")))));
    }

    // ---------------------------------------------------------------------
    // CORRECTIF 11 (10/12) : l'interrupteur animé clair / sombre de l'en-tête.
    // Ce que ces cas prouvent, et ce qu'ils ne prouvent pas : ils vérifient le CONTRAT
    // (taille du composant, geste, signal, état, refus de couper une animation) et deux
    // pixels témoins. Ils ne jugent pas la beauté de l'animation : cela se regarde, et
    // c'est la recette de Stane. La fidélité au composant d'origine se mesure ailleurs —
    // PREUVES/ contient les images côte à côte et RAPPORT_VALIDATION.md l'écart chiffré.
    // ---------------------------------------------------------------------
    void l_interrupteur_a_la_taille_du_composant()
    {
        InterrupteurTheme interrupteur;
        // 130 x 50 : les nombres du CSS, pas une taille « à peu près ».
        QCOMPARE(interrupteur.width(), 130);
        QCOMPARE(interrupteur.height(), 50);
        QCOMPARE(interrupteur.sizeHint(), QSize(130, 50));
        // Il doit être atteignable au clavier : c'est un contrôle, pas une image.
        QCOMPARE(interrupteur.focusPolicy(), Qt::StrongFocus);
        QVERIFY(!interrupteur.accessibleName().isEmpty());
    }

    void le_clic_annonce_le_mode_inverse()
    {
        InterrupteurTheme interrupteur;
        interrupteur.set_sombre(false);
        QSignalSpy demande(&interrupteur, &InterrupteurTheme::mode_demande);

        interrupteur.click();

        QCOMPARE(demande.count(), 1);
        QCOMPARE(demande.at(0).at(0).toBool(), true);
        QVERIFY2(interrupteur.est_sombre(), "après le clic, l'interrupteur se sait sombre");
        QVERIFY2(interrupteur.toolTip().contains(QStringLiteral("clair")),
                 "l'infobulle dit ce que le geste VA faire, pas ce qui est déjà fait");
    }

    // La fenêtre applique le thème, reçoit theme_change et rappelle set_sombre() : si cet
    // appel coupait l'animation, le geste de l'utilisateur serait interrompu au premier
    // millième de seconde. C'est le piège que ce cas surveille.
    void set_sombre_du_meme_etat_ne_coupe_pas_l_animation()
    {
        InterrupteurTheme interrupteur;
        interrupteur.set_sombre(false);
        interrupteur.click();               // lance l'animation vers le sombre
        QTest::qWait(120);
        const qreal pendant = interrupteur.avancement();
        QVERIFY2(pendant < 0.99, "l'animation doit être en cours (sinon le cas ne prouve rien)");

        interrupteur.set_sombre(true);      // ce que fait rafraichir_action_theme()

        QCOMPARE(interrupteur.avancement(), pendant);   // ni remise à zéro, ni saut à l'arrivée
        // QPropertyAnimation ne peut pas faire avancer le temps ici : on vérifie seulement
        // que l'état n'a pas été écrasé et que l'animation est toujours la même.
        QTest::qWait(700);
        QCOMPARE(interrupteur.avancement(), qreal(1.0));
        QVERIFY(interrupteur.est_sombre());
    }

    void set_sombre_par_le_menu_ne_previent_personne()
    {
        InterrupteurTheme interrupteur;
        interrupteur.set_sombre(false);
        QSignalSpy demande(&interrupteur, &InterrupteurTheme::mode_demande);

        interrupteur.set_sombre(true);      // geste venu du menu ou du raccourci

        QCOMPARE(demande.count(), 0);       // la fenêtre le sait déjà : pas de boucle
        QVERIFY(interrupteur.est_sombre());
    }

    void un_interrupteur_nait_dans_le_theme_courant()
    {
        // Le composant lit le mode du socle à la naissance : un interrupteur construit en
        // thème sombre est déjà en position « nuit », sans qu'on ait à le lui dire.
        Theme::appliquer(Theme::Mode::Sombre);
        InterrupteurTheme ignorant;
        QVERIFY(ignorant.est_sombre());
        Theme::appliquer(Theme::Mode::Clair);
        InterrupteurTheme clair;
        QVERIFY(!clair.est_sombre());
    }

    void le_clavier_bascule_aussi()
    {
        InterrupteurTheme interrupteur;
        interrupteur.set_sombre(false);
        QSignalSpy demande(&interrupteur, &InterrupteurTheme::mode_demande);

        QTest::keyClick(&interrupteur, Qt::Key_Space);

        QCOMPARE(demande.count(), 1);
        QVERIFY(interrupteur.est_sombre());
    }

    // Deux pixels témoins, aux deux états de repos : la piste prend la teinte du composant,
    // et la pastille est du bon côté. Un interrupteur « à l'envers » (pastille à gauche en
    // clair) passerait tous les cas précédents : celui-ci ne le laisse pas passer.
    void les_deux_etats_de_repos_se_peignent_comme_le_composant()
    {
        const Theme::TeintesInterrupteur &teintes = Theme::interrupteur();

        InterrupteurTheme interrupteur;
        interrupteur.resize(130, 50);

        interrupteur.set_sombre(true);
        QImage sombre(130, 50, QImage::Format_ARGB32_Premultiplied);
        sombre.fill(Qt::transparent);
        interrupteur.render(&sombre);

        QCOMPARE(QColor(sombre.pixel(100, 25)), QColor(teintes.glissiere_sombre)); // piste à droite
        QVERIFY2(QColor(sombre.pixel(25, 25)).lightness() > 200,
                 "en sombre, la pastille est à GAUCHE");

        interrupteur.set_sombre(false);
        QImage clair(130, 50, QImage::Format_ARGB32_Premultiplied);
        clair.fill(Qt::transparent);
        interrupteur.render(&clair);

        QCOMPARE(QColor(clair.pixel(60, 25)), QColor(teintes.glissiere_claire));  // piste à gauche
        QVERIFY2(QColor(clair.pixel(105, 25)).lightness() > 200,
                 "en clair, la pastille est à DROITE");
    }
};

QTEST_MAIN(TestTheme)
#include "test_theme.moc"
