// Rôle : catalogue extensible et recherche normalisée de commandes S11.
// Module : S11   Auteur : équipe Ca$hfl00d
#ifndef CATALOGUE_COMMANDES_H
#define CATALOGUE_COMMANDES_H
#include <QList>
#include <QString>
#include <QStringList>
#include "ui/icones.h"
struct CommandePalette
{
    QString id;
    QString libelle;
    QStringList mots_cles;
    Icones::Nom icone = Icones::Nom::Aucune;
    bool disponible = true;
    QString raison;
};
class CatalogueCommandes
{
public:
    static QList<CommandePalette> construire();
    static QList<CommandePalette> filtrer(const QList<CommandePalette> &commandes, const QString &texte);
};
#endif
