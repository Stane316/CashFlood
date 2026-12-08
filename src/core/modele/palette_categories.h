// ----------------------------------------------------------------------------
// palette_categories.h
// Rôle    : les couleurs des catégories — la liste, le format, le défaut (BO-3, CO-1 à CO-4).
// Module  : M3 / bonus BO-3 (couleurs)   Auteur : Stane   Date : 08/12/2026
// Remarque: aucun en-tête de QtWidgets ici. Le noyau ne dessine rien : il décide seulement
//           ce qu'est une couleur acceptable, comment l'écrire, et quelle couleur revient à
//           une nouvelle catégorie. L'interface (pastilles, listes déroulantes) ne fait que
//           lire ce que ce fichier rend — c'est ce qui permet de tester la règle sans écran.
// ----------------------------------------------------------------------------
#ifndef PALETTE_CATEGORIES_H
#define PALETTE_CATEGORIES_H

#include <QString>
#include <QStringList>

namespace PaletteCategories {

// Les huit teintes de la palette, dans l'ordre de service. Elles sont volontairement peu
// nombreuses : au-delà, deux catégories se ressemblent et la pastille ne distingue plus rien.
QStringList couleurs();

// La couleur de « Divers » : grise, parce que cette catégorie ne se choisit pas, elle
// recueille ce qui reste (RM-K2). Elle est hors palette pour ne jamais être réattribuée
// comme couleur de défaut d'une catégorie neuve.
QString neutre();

// Vrai si le texte est exactement « #RRGGBB », six chiffres hexadécimaux, rien d'autre.
// La comparaison est insensible à la casse : #FF9F0A et #ff9f0a sont la même couleur.
bool est_valide(const QString &couleur);

// Vrai si la couleur est utilisable telle quelle : vide (l'appelant en choisira une) ou
// valide. C'est la seule question que pose le service avant d'écrire en base.
bool est_acceptee(const QString &couleur);

// La forme sous laquelle une couleur est enregistrée : espaces retirés, minuscules.
// Rend un texte vide si la couleur n'est pas valide — on ne normalise jamais l'inacceptable.
QString normaliser(const QString &couleur);

// La couleur de défaut du rang demandé (1 pour la première catégorie de la liste).
// Le rang est ramené dans la palette par modulo, y compris négatif : une base qui contient
// plus de huit catégories ne plante pas et ne rend jamais un texte vide.
QString pour_defaut(int rang);

// La première couleur de la palette qu'aucune catégorie ne porte déjà (comparaison
// insensible à la casse). Si les huit sont prises, rend la dernière : mieux vaut une
// couleur en double qu'une catégorie sans couleur, qui serait invisible en pastille.
QString premiere_libre(const QStringList &prises);

} // namespace PaletteCategories

#endif // PALETTE_CATEGORIES_H
