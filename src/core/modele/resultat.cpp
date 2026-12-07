// ----------------------------------------------------------------------------
// resultat.cpp
// Rôle    : implementation de resultat.h : les deux fabriques et les deux lectures.
// Module  : M1 (modele), RT-07
// Auteur  : Stane            Date : 26/11/2026
// ----------------------------------------------------------------------------
#include "resultat.h"

Resultat Resultat::ok(qint64 id_cree)
{
    Resultat resultat;
    resultat.m_est_succes = true;
    resultat.m_id_cree = id_cree;
    return resultat;
}

Resultat Resultat::erreur(const QString &message)
{
    Resultat resultat;
    resultat.m_est_succes = false;
    resultat.m_message = message;
    return resultat;
}

bool Resultat::est_succes() const
{
    return m_est_succes;
}

QString Resultat::message() const
{
    return m_message;
}

qint64 Resultat::id_cree() const
{
    return m_id_cree;
}
