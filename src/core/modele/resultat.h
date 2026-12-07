// ----------------------------------------------------------------------------
// resultat.h
// Rôle    : le retour de toute operation qui peut echouer : succes, ou message deja destine a
//           l'utilisateur.
// Module  : M1 (modele), RT-07
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#ifndef RESULTAT_H
#define RESULTAT_H

#include <QString>

// Retour de toute operation qui peut echouer. On n'utilise pas d'exceptions (RT-07) :
// l'appelant doit regarder le resultat, et le message d'erreur est deja destine a l'utilisateur.
class Resultat
{
public:
    // Fabrique un succes ; id_cree vaut l'identifiant cree, ou 0 si l'operation n'en cree pas.
    static Resultat ok(qint64 id_cree = 0);

    // Fabrique un echec : le message doit pouvoir etre affiche tel quel a l'utilisateur.
    static Resultat erreur(const QString &message);

    bool est_succes() const;
    QString message() const;
    qint64 id_cree() const;

private:
    // Prive : on est oblige de passer par ok() ou erreur(), donc jamais de resultat "indefini".
    Resultat() = default;

    bool m_est_succes = false;
    QString m_message;
    qint64 m_id_cree = 0;
};

#endif // RESULTAT_H
