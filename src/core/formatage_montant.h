// ----------------------------------------------------------------------------
// formatage_montant.h
// Rôle    : l'unique fonction d'affichage des montants et l'unique fonction de lecture d'un
//           montant saisi (RT-02, décision E4 du dossier 02).
// Module  : M2 (comptes), étape U0 — outil partagé par tout le projet.
// Auteur  : Stane (tâche reprise à Flavia, décision D14 du 01/12/2026)   Date : 01/12/2026
// ----------------------------------------------------------------------------
#ifndef FORMATAGE_MONTANT_H
#define FORMATAGE_MONTANT_H

#include <QString>

// « 1234567 » -> « 1 234 567 FCFA ». Le séparateur de milliers est TOUJOURS l'espace insécable
// U+00A0, quelle que soit la version de Qt : QLocale en donne un différent selon la version
// (U+202F avec Qt 5.15, autre chose avec 5.12), or l'affichage doit être identique partout
// (RT-02). C'est la raison d'être de cette fonction : ne pas appeler QLocale pour un montant.
QString formater_montant(qint64 montant);

// « 1 000 FCFA » -> 1000. Tolérant sur la saisie : espaces ordinaires, insécables (U+00A0) et
// fines (U+202F), signe moins, suffixe « FCFA » facultatif. Strict sur le fond : ni virgule,
// ni point, ni exposant (le franc CFA n'a pas de subdivision d'usage, RT-01).
// « lisible » reçoit vrai si et seulement si le texte est un entier exploitable ; la fonction
// renvoie alors la valeur, et 0 sinon (un appelant qui ignore « lisible » ne peut donc pas
// confondre un échec avec le montant zéro : c'est pourquoi le paramètre est là).
qint64 lire_montant(const QString &texte, bool *lisible = nullptr);

#endif // FORMATAGE_MONTANT_H
