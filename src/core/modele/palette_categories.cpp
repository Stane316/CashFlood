// ----------------------------------------------------------------------------
// palette_categories.cpp
// Rôle    : la palette des catégories et ses règles de format (BO-3).
// Module  : M3 / bonus BO-3 (couleurs)   Auteur : Stane   Date : 08/12/2026
// ----------------------------------------------------------------------------
#include "core/modele/palette_categories.h"

#include <QRegularExpression>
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

} // namespace PaletteCategories
