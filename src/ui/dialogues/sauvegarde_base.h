// ----------------------------------------------------------------------------
// sauvegarde_base.h
// Role : les deux gestes d'interface lies a la sauvegarde, partages par la page Reglages (bouton
//        « Sauvegarder la base… »), la fenetre de reinitialisation (« Parcourir… ») et, plus tard,
//        le menu Fichier (« Sauvegarder la base… », fiche M8). Etape U3 de la fiche M7.
// Module : M7 (reinitialisation et sauvegarde), etage U   Auteur : Stane   Date : 05/12/2026
// Remarque : un seul endroit connait le filtre de fichiers et le dossier de depart : les ecrans
//            ne peuvent pas diverger. Aucune regle metier ici : le service decide.
// ----------------------------------------------------------------------------
#ifndef SAUVEGARDE_BASE_H
#define SAUVEGARDE_BASE_H

#include <QString>

class QWidget;
class ServiceDonnees;

namespace SauvegardeBase
{
// Ouvre la boite « Enregistrer sous ». Renvoie le chemin choisi, ou une chaine vide si
// l'utilisateur annule. La boite demande elle-meme confirmation avant de remplacer un fichier.
QString choisir_destination(QWidget *parent, const ServiceDonnees *service);

// Choisir un emplacement, sauvegarder, puis dire a l'utilisateur ce qui s'est passe.
// Branchee aussi sur l'action « Sauvegarder la base… » du menu Fichier (fiche M8).
void sauvegarder_avec_dialogue(ServiceDonnees *service, QWidget *parent);
} // namespace SauvegardeBase

#endif // SAUVEGARDE_BASE_H
