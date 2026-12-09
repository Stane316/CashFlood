// ----------------------------------------------------------------------------
// dialogue_transaction.h
// Role : saisir une operation (creation) ou corriger une operation existante.
// Module : M4 (transactions), fiche M4 etape U3 (maquette 2)   Auteur : Stane   Date : 03/12/2026
// Remarque : accept() est redefini (exigence de la fiche M4, U3) : la fenetre ne se
//            ferme qu'en cas de succes. Un montant nul, une date invalide ou un
//            refus du service laissent la fenetre ouverte, avec le message du service.
// ----------------------------------------------------------------------------
#ifndef DIALOGUE_TRANSACTION_H
#define DIALOGUE_TRANSACTION_H

#include <QDialog>

#include "core/modele/transaction.h"

struct SaisieAnalysee;
class ServiceTransaction;
class ServiceCompte;
class ServiceCategorie;
class ServiceEtiquette;
class QLabel;
class ChampMontant;
class QListWidget;
class QPushButton;

namespace Ui { class DialogueTransaction; }

class DialogueTransaction : public QDialog
{
    Q_OBJECT

public:
    // « existant » avec id == 0 : creation. Sinon modification de cette operation.
    // S2c : les deux listes se remplissent par les services (lister(), divers()) ; le
    // dialogue ne voit plus aucun depot.
    DialogueTransaction(ServiceTransaction *service,
                        ServiceCompte *comptes,
                        ServiceCategorie *categories,
                        const Transaction &existant,
                        QWidget *parent = nullptr);
    ~DialogueTransaction() override;

    // Identifiant de l'operation enregistree (0 si la fenetre a ete annulee).
    int id_enregistre() const;
    void appliquer_saisie_rapide(const SaisieAnalysee &saisie);

    // ----------------------------------------------------------------------
    // Sprint 08 (BO-3) : le champ « Etiquettes », a selection multiple.
    // ----------------------------------------------------------------------
    // Installe APRES la construction, et non par le constructeur : la signature du dialogue
    // ne change donc pas d'un caractere, et les appelants existants (page Transactions,
    // test_dialogue_solde de C13) continuent de compiler et de passer sans modification.
    // Un dialogue qui n'appelle pas cette methode est exactement celui d'avant.
    void installer_etiquettes(ServiceEtiquette *service);

    // Les identifiants coches, dans l'ordre de la liste. Vide = aucune etiquette.
    QList<int> etiquettes_cochees() const;

public slots:
    // Redefini : construit la transaction, interroge le service, ne ferme qu'en cas
    // de succes. C'est ce qui rend vraie la recette R3 de la fiche M4 (montant 0,
    // puis « abc », puis « 12,5 » : la fenetre reste ouverte, rien n'est enregistre).
    void accept() override;

private:
    void remplir_listes();
    void preparer_messages_erreur();
    // C14 : Depense / Revenu doit se voir comme un choix, pas comme du texte.
    void habiller_type();
    void effacer_erreurs();
    void montrer_erreur(QLabel *etiquette, const QString &message);
    // Le service renvoie UN message, deja redige pour l'utilisateur. On ne le reecrit
    // pas : on choisit seulement sous quel champ l'afficher, d'apres son sujet.
    QLabel *etiquette_pour_message(const QString &message) const;

    // C13 (11/12/2026) : le solde du compte choisi, affiche au moment ou l'on decide de
    // depenser. Le montant saisi a la creation d'un compte n'apparaissait nulle part hors
    // de la page Comptes. Ce n'est PAS une regle nouvelle : PQ-3 autorise un solde negatif
    // (affiche en rouge sur la page Comptes), et l'enregistrement n'est jamais bloque.
    // Sprint 08 : remplit la liste a cocher, avec la puce de chaque etiquette.
    void remplir_etiquettes();
    void ajouter_etiquette_a_la_volee();
    // Ecrit les etiquettes cochees sur une operation deja enregistree.
    bool enregistrer_etiquettes(int transaction_id);

    void installer_solde_du_compte();
    void rafraichir_solde_du_compte();
    // Solde du compte AVANT l'operation ouverte : en modification, le solde calcule par le
    // service contient deja l'operation en cours. Le retirer evite de la compter deux fois.
    qint64 solde_du_compte(int compte_id, bool *trouve) const;

    Ui::DialogueTransaction *m_ui;
    ServiceTransaction *m_service;
    ServiceCompte *m_comptes;
    ServiceCategorie *m_categories;
    Transaction m_existant;
    int m_id_enregistre = 0;
    bool m_date_rapide_a_choisir = false;

    QLabel *m_erreur_montant = nullptr;
    // C14 : « chiffres seulement » sur le montant, et selection Depense/Revenu lisible.
    ChampMontant *m_saisie_montant = nullptr;
    QLabel *m_erreur_date = nullptr;
    QLabel *m_erreur_compte = nullptr;
    QLabel *m_erreur_categorie = nullptr;
    QLabel *m_erreur_description = nullptr;
    QLabel *m_solde_compte = nullptr;
    QLabel *m_alerte_solde = nullptr;

    // Sprint 08 : nuls tant que installer_etiquettes() n'a pas ete appelee.
    ServiceEtiquette *m_service_etiquettes = nullptr;
    QListWidget *m_liste_etiquettes = nullptr;
    QPushButton *m_bouton_etiquette = nullptr;
    QLabel *m_aide_etiquettes = nullptr;
    QLabel *m_erreur_etiquette = nullptr;
};

#endif // DIALOGUE_TRANSACTION_H
