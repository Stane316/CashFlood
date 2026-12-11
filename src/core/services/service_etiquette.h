// ----------------------------------------------------------------------------
// service_etiquette.h
// Rôle : les règles des étiquettes libres.
// Remarque : aucune étiquette système n'existe actuellement. La suppression est néanmoins
// protégée par le service pour préserver la compatibilité avec les données enregistrées.
//           Aucun en-tête de QtWidgets ici : le service n'affiche rien, il renvoie un
//           Resultat et l'interface affiche son message.
// ----------------------------------------------------------------------------
#ifndef SERVICE_ETIQUETTE_H
#define SERVICE_ETIQUETTE_H

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include "core/modele/etiquette.h"
#include "core/modele/resultat.h"

class DepotEtiquette;
class GestionnaireBase;

// Les regles des etiquettes : nom, unicite, couleur, suppression protegee, liaisons.
// Elle n'ecrit rien elle-meme (c'est DepotEtiquette) et n'affiche rien (c'est la page).
class ServiceEtiquette : public QObject
{
    Q_OBJECT

public:
    // 30 caractères : plus court qu'une catégorie (40). Une étiquette s'affiche dans une
    // puce, à côté d'une autre, dans une colonne de tableau : au-delà de 30, elle ne
    // tiendrait de toute façon pas, et le tableau la couperait.
    enum { LONGUEUR_NOM_MAX = 30 };

    ServiceEtiquette(DepotEtiquette *depot, GestionnaireBase *gestionnaire,
                     QObject *parent = nullptr);

    QList<Etiquette> lister() const;
    // Avec le nombre d'opérations qui portent chaque étiquette : c'est ce que la gestion
    // affiche, et ce que la confirmation de suppression annonce.
    QList<Etiquette> lister_avec_nombres() const;

    Etiquette trouver(int id) const;

    // Nom obligatoire (espaces retirés), unique sans casse ni accents, couleur valide ou
    // attribuée dans la palette. Une couleur VIDE n'est pas une faute : le service donne la
    // première teinte de la palette qu'aucune étiquette ne porte.
    Resultat creer(const QString &nom, const QString &couleur = QString());

    // Même règles, avec ignorer_id : une étiquette peut changer la casse de son nom.
    // Une couleur vide CONSERVE la couleur enregistrée ; une couleur mal écrite est refusée.
    Resultat renommer(int id, const QString &nom, const QString &couleur = QString());

    // Refuser la suppression d'une étiquette système. Pour les autres étiquettes, supprimer
    // les associations en cascade tout en conservant les opérations.
    Resultat supprimer(int id);

    // Nombre d'opérations qui portent cette étiquette (ce que la confirmation annonce).
    int nombre_transactions(int id) const;

    // --- Les liaisons ------------------------------------------------------
    // Remplace les étiquettes d'une opération, dans UNE transaction SQL : une
    // opération ne se retrouve jamais à moitié étiquetée.
    Resultat affecter(int transaction_id, const QList<int> &etiquettes);

    QList<int> etiquettes_de(int transaction_id) const;

    // Les noms, dans l'ordre d'affichage : c'est ce que le tableau écrit (« #maison »).
    QStringList noms_de(int transaction_id) const;

    // Les couleurs déjà portées, pour savoir laquelle est libre.
    QStringList couleurs_prises() const;

signals:
    // Émis après chaque modification réussie, jamais après un échec. La page des
    // opérations s'y branche : une étiquette renommée change le tableau sans redémarrage.
    void etiquettes_modifiees();

private:
    bool est_pret() const;
    Resultat verifier_nom(const QString &nom, int ignorer_id, QString *nom_propre) const;

    DepotEtiquette *m_depot;
    GestionnaireBase *m_gestionnaire;
};

#endif // SERVICE_ETIQUETTE_H
