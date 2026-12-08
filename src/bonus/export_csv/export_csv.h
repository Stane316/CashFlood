// ----------------------------------------------------------------------------
// export_csv.h
// Rôle    : transformer des transactions en texte CSV (BO-2, S10).
// Module  : BO-2 (export CSV)   Exigences : BO-2/EX-1 a EX-5 · fiche Travaux/BONUS/FICHE_BO2_EXPORT_CSV.md
// Auteur  : Stane               Date : 08/12/2026
//
// Pourquoi dans src/bonus/ et non dans src/core/ : l'export CSV est un BONUS (Dossier 01,
// § 8.2). L'architecture du depot lui donne sa place : src/bonus/<nom>/, avec son propre
// .pri, et une seule ligne dans bonus.pri. Un bonus doit pouvoir etre retire sans toucher au
// coeur du produit : deplacer ce dossier et retirer sa ligne de bonus.pri suffit.
//
// Ce module ne dépend PAS de QtWidgets : il ne sait pas qu'il y a un écran, un bouton ou une
// boîte de dialogue. C'est ce qui le rend testable sans fenêtre — donc vérifiable — et ce qui
// permettra un jour un export par ligne de commande sans rien changer ici.
//
// Le format, décidé par la fiche BO-2 :
//   - séparateur « ; » (le tableur français, et Excel en français, l'attend) ;
//   - UTF-8 AVEC BOM : sans le BOM, Excel ouvre le fichier en ANSI et « Catégories » devient
//     Â« CatÃ©gories Â» ;
//   - montants en entiers, sans séparateur de milliers : 73000, pas « 73 000 » ni « 73 000 FCFA » ;
//   - dates AAAA-MM-JJ (ISO 8601), la seule écriture qui se trie bien dans un tableur ;
//   - un champ qui contient « ; », un guillemet ou un saut de ligne est mis entre guillemets,
//     et ses guillemets sont doublés (RFC 4180).
// ----------------------------------------------------------------------------
#ifndef EXPORT_CSV_H
#define EXPORT_CSV_H

#include <QHash>
#include <QList>
#include <QString>

#include "core/modele/resultat.h"
#include "core/modele/transaction.h"

namespace ExportCsv
{
// La première ligne du fichier, sans BOM (le BOM n'est jamais dans le texte : il est écrit
// par ecrire(), en tête du FICHIER — voir la note dans en_texte()).
QString en_tete();

// Une ligne, avec les noms du compte et de la catégorie quand ils sont connus. Un identifiant
// inconnu laisse la colonne vide : on n'écrit jamais « 3 » à la place d'un nom.
QString ligne(const Transaction &transaction, const QString &nom_du_compte,
              const QString &nom_de_la_categorie);

// Tout le texte du fichier, SANS BOM (il est ajouté par ecrire()) : une QString n'a pas
// d'encodage, et Qt supprime le BOM à la lecture — le porter ici serait double. L'ordre des
// transactions est celui de la liste reçue : c'est
// l'ordre que l'utilisateur voit à l'écran (date décroissante, ou le tri de la page).
QString en_texte(const QList<Transaction> &transactions,
                 const QHash<int, QString> &noms_des_comptes = QHash<int, QString>(),
                 const QHash<int, QString> &noms_des_categories = QHash<int, QString>());

// Écrit le fichier. Refuse un chemin vide et une liste vide : un export qui ne contient rien
// est une erreur à dire, pas un fichier vide à laisser croire qu'il est complet.
Resultat ecrire(const QList<Transaction> &transactions, const QString &chemin,
                const QHash<int, QString> &noms_des_comptes = QHash<int, QString>(),
                const QHash<int, QString> &noms_des_categories = QHash<int, QString>());

// Un champ protégé selon RFC 4180 : entre guillemets si nécessaire, guillemets doublés.
// Public parce que les cinq tests du lot le vérifient directement.
QString proteger(const QString &champ);
} // namespace ExportCsv

#endif // EXPORT_CSV_H
