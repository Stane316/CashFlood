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

// Les hUIT teintes des CATÉGORIES, dans l'ordre de service (BO-3, livrées au sprint 01).
// Elles ne changent pas au sprint 08 : c'est ce qui garantit qu'aucune couleur enregistrée
// ne bouge et que le sélecteur de couleur des catégories (CO-11, neuf choix) reste identique.
QStringList couleurs();

// Sprint 08 (BO-3, palette 8 -> 12) : les QUATRE teintes ajoutées, à la suite des huit
// précédentes. Elles sont placées en fin de liste, et non intercalées, pour que le rang de
// chaque ancienne couleur reste le même (deux bases neuves gardent donc exactement les mêmes
// couleurs de catégories, D4).
// Le choix de ces quatre teintes est mesuré, pas décoratif : chacune appartient à une famille
// de teinte encore libre (indigo, turquoise, sable, magenta) et chacune atteint le seuil de
// 3:1 sur les deux surfaces du produit après passage par teinte_lisible() (voir plus bas).
QStringList couleurs_ajoutees();

// Les DOUZE teintes : les huit des catégories, puis les quatre des étiquettes. C'est la
// palette que lit le sélecteur d'une étiquette.
QStringList couleurs_etendues();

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

// --- Lisibilité mesurée (sprint 08) -----------------------------------------
// Rapport de contraste WCAG entre deux couleurs « #RRGGBB » (1,0 à 21,0). Rend 0 si l'une
// des deux n'est pas une couleur valide : on ne fabrique jamais un nombre au hasard.
double contraste(const QString &couleur, const QString &fond);

// La teinte telle qu'elle doit être PEINTE sur ce fond pour rester visible : la couleur
// elle-même si son contraste atteint 3:1, sinon la même teinte éclaircie ou assombrie par
// pas de 4 % jusqu'à l'atteindre. La couleur ENREGISTRÉE n'est jamais modifiée : c'est une
// correction d'affichage, mesurée, et c'est la seule façon de tenir la promesse « lisible en
// clair et en sombre » avec une palette qui contient des jaunes et des cyans (mesure du
// 13/12/2026 : #ffd60a donne 1,41:1 sur blanc, #64d2ff 1,72:1).
QString teinte_lisible(const QString &couleur, const QString &fond);

// La première couleur de la palette qu'aucune catégorie ne porte déjà (comparaison
// insensible à la casse). Si les huit sont prises, rend la dernière : mieux vaut une
// couleur en double qu'une catégorie sans couleur, qui serait invisible en pastille.
QString premiere_libre(const QStringList &prises);

} // namespace PaletteCategories

#endif // PALETTE_CATEGORIES_H
