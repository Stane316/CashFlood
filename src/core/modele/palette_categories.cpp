// ----------------------------------------------------------------------------
// palette_categories.cpp
// Rôle    : la palette des catégories et ses règles de format (BO-3).
// Module  : M3 / bonus BO-3 (couleurs)   Auteur : Stane   Date : 08/12/2026
// ----------------------------------------------------------------------------
#include "core/modele/palette_categories.h"

#include <QRegularExpression>
#include <QtMath>
#include <QSet>

namespace PaletteCategories {

QStringList couleurs()
{
    // Les huit teintes du système, du rouge au rose en passant par le vert et le bleu :
    // une teinte par famille, de quoi distinguer huit catégories voisines à l'œil nu.
    return QStringList() << QStringLiteral("#ff453a") // rouge
                         << QStringLiteral("#ff9f0a") // orange
                         << QStringLiteral("#ffd60a") // jaune
                         << QStringLiteral("#32d74b") // vert
                         << QStringLiteral("#64d2ff") // cyan
                         << QStringLiteral("#0a84ff") // bleu
                         << QStringLiteral("#bf5af2") // violet
                         << QStringLiteral("#ff375f"); // rose
}

QStringList couleurs_ajoutees()
{
    // Quatre familles encore libres, mesurées le 13/12/2026 sur les deux surfaces du produit
    // (#ffffff en clair, #191d25 en sombre) : indigo 5,06 / 3,34 · turquoise 3,18 / 6,87 ·
    // sable 3,50 / 4,82 · magenta 3,94 / 4,29. Aucune ne ressemble à une teinte déjà servie.
    return QStringList() << QStringLiteral("#5e5ce6") // indigo
                         << QStringLiteral("#0f8f86") // turquoise fonce
                         << QStringLiteral("#b0895f") // sable
                         << QStringLiteral("#d946a0"); // magenta
}

QStringList couleurs_etendues()
{
    return couleurs() + couleurs_ajoutees();
}

QString neutre()
{
    return QStringLiteral("#8e8e93");
}

bool est_valide(const QString &couleur)
{
    // \A et \z, et non ^ et $ : sans eux, « #ff9f0a\n » passerait pour une couleur valide
    // et la pastille serait peinte avec un texte que Qt ne sait pas lire.
    static const QRegularExpression format(QStringLiteral("\\A#[0-9A-Fa-f]{6}\\z"));
    return format.match(couleur).hasMatch();
}

bool est_acceptee(const QString &couleur)
{
    // Vide n'est pas faux : c'est « je n'ai pas de couleur », et le service en attribue une.
    // Invalide, en revanche, est une faute de saisie : elle est refusée, jamais corrigée
    // en silence (une couleur remplacée sans le dire serait pire qu'un refus).
    return couleur.trimmed().isEmpty() || est_valide(couleur.trimmed());
}

QString normaliser(const QString &couleur)
{
    const QString propre = couleur.trimmed();
    if (!est_valide(propre)) {
        return QString();
    }
    // Minuscules : deux écritures de la même couleur doivent se comparer égales, sinon la
    // détection du doublon de couleur (premiere_libre) laisserait passer un doublon.
    return propre.toLower();
}

QString pour_defaut(int rang)
{
    const QStringList palette = couleurs();
    const int taille = palette.size();
    if (taille == 0) {
        return neutre();
    }
    // Modulo positif : ((rang - 1) % taille + taille) % taille accepte un rang négatif ou
    // nul sans sortir de la liste (en C++, -1 % 8 vaut -1, pas 7).
    const int index = (((rang - 1) % taille) + taille) % taille;
    return palette.at(index);
}

QString premiere_libre(const QStringList &prises)
{
    const QStringList palette = couleurs();
    if (palette.isEmpty()) {
        return neutre();
    }

    QSet<QString> occupees;
    for (const QString &couleur : prises) {
        const QString propre = normaliser(couleur);
        if (!propre.isEmpty()) {
            occupees.insert(propre);
        }
    }

    for (const QString &couleur : palette) {
        if (!occupees.contains(couleur)) {
            return couleur;
        }
    }

    // Les huit sont prises : on rend la dernière plutôt que rien. Une catégorie sans couleur
    // n'aurait pas de pastille, et l'utilisateur croirait le bonus en panne.
    return palette.last();
}

double contraste(const QString &couleur, const QString &fond)
{
    if (!est_valide(couleur) || !est_valide(fond)) {
        return 0.0;
    }

    // Luminance relative WCAG 2.1 : on linearise chaque canal, puis on pondere par la
    // sensibilité de l'oeil (rouge 0,2126 · vert 0,7152 · bleu 0,0722).
    const auto luminance = [](const QString &texte) {
        const QString hexa = texte.mid(1);
        const double canaux[3] = { hexa.mid(0, 2).toInt(nullptr, 16) / 255.0,
                                   hexa.mid(2, 2).toInt(nullptr, 16) / 255.0,
                                   hexa.mid(4, 2).toInt(nullptr, 16) / 255.0 };
        double linearise[3] = { 0.0, 0.0, 0.0 };
        for (int i = 0; i < 3; ++i) {
            const double c = canaux[i];
            linearise[i] = (c <= 0.03928) ? (c / 12.92) : qPow((c + 0.055) / 1.055, 2.4);
        }
        return 0.2126 * linearise[0] + 0.7152 * linearise[1] + 0.0722 * linearise[2];
    };

    const double une = luminance(couleur);
    const double autre = luminance(fond);
    const double claire = qMax(une, autre);
    const double sombre = qMin(une, autre);
    return (claire + 0.05) / (sombre + 0.05);
}

QString teinte_lisible(const QString &couleur, const QString &fond)
{
    const QString propre = normaliser(couleur);
    if (propre.isEmpty() || !est_valide(fond)) {
        return propre;   // rien de mesurable : on ne peint pas une couleur inventee
    }

    const double seuil = 3.0;
    if (contraste(propre, fond) >= seuil) {
        return propre;
    }

    // Sur un fond clair on assombrit, sur un fond sombre on éclaircit : c'est le sens dans
    // lequel la teinte s'éloigne du fond sans changer de famille.
    const bool fond_clair = contraste(fond, QStringLiteral("#ffffff")) < 4.0;
    const int cible = fond_clair ? 0 : 255;

    const int r = propre.mid(1, 2).toInt(nullptr, 16);
    const int v = propre.mid(3, 2).toInt(nullptr, 16);
    const int b = propre.mid(5, 2).toInt(nullptr, 16);

    // Pas de 4 % : 25 essais au plus, et le résultat reste la même teinte à l'oeil.
    for (int pas = 1; pas <= 25; ++pas) {
        const double poids = qMin(1.0, pas * 0.04);
        const int melange[3] = { qRound(r + (cible - r) * poids),
                                 qRound(v + (cible - v) * poids),
                                 qRound(b + (cible - b) * poids) };
        const QString essai = QStringLiteral("#%1%2%3")
                                  .arg(melange[0], 2, 16, QLatin1Char('0'))
                                  .arg(melange[1], 2, 16, QLatin1Char('0'))
                                  .arg(melange[2], 2, 16, QLatin1Char('0'));
        if (contraste(essai, fond) >= seuil) {
            return essai;
        }
    }

    // Extrême : ni le blanc ni le noir n'échouent, mais on ne renvoie jamais autre chose
    // qu'une couleur valide.
    return fond_clair ? QStringLiteral("#000000") : QStringLiteral("#ffffff");
}

} // namespace PaletteCategories
