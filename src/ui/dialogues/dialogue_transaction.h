// ----------------------------------------------------------------------------
// dialogue_transaction.h
// Role : saisir une operation (creation) ou corriger une operation existante.
// Remarque: accept est redefini (exigence de la règle des transactions): la fenetre ne se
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
    // les deux listes se remplissent par les services (lister, divers) ; le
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
    // le champ « Etiquettes », a selection multiple.
    // ----------------------------------------------------------------------
    // Installer après la construction pour conserver la signature du constructeur et permettre
    // aux appelants qui ne gèrent pas les étiquettes de continuer à utiliser le dialogue.
    void installer_etiquettes(ServiceEtiquette *service);

    // Les identifiants coches, dans l'ordre de la liste. Vide = aucune etiquette.
    QList<int> etiquettes_cochees() const;

public slots:
    // Construire la transaction et interroger le service; ne fermer le dialogue qu'en cas de
    // succès, afin de permettre la correction des saisies invalides.
    void accept() override;

private:
    void remplir_listes();
    void preparer_messages_erreur();
    // Depense / Revenu doit se voir comme un choix, pas comme du texte.
    void habiller_type();
    void effacer_erreurs();
    void montrer_erreur(QLabel *etiquette, const QString &message);
    // Le service renvoie UN message, deja redige pour l'utilisateur. On ne le reecrit
    // pas : on choisit seulement sous quel champ l'afficher, d'apres son sujet.
    QLabel *etiquette_pour_message(const QString &message) const;

    // (11/12/2026) : le solde du compte choisi, affiche au moment ou l'on decide de
    // depenser. Le montant saisi a la creation d'un compte n'apparaissait nulle part hors
    // de la page Comptes. Ce n'est PAS une regle nouvelle : autorise un solde negatif
    // (affiche en rouge sur la page Comptes), et l'enregistrement n'est jamais bloque.
    // remplit la liste a cocher, avec la puce de chaque etiquette.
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
    // « chiffres seulement » sur le montant, et selection Depense/Revenu lisible.
    ChampMontant *m_saisie_montant = nullptr;
    QLabel *m_erreur_date = nullptr;
    QLabel *m_erreur_compte = nullptr;
    QLabel *m_erreur_categorie = nullptr;
    QLabel *m_erreur_description = nullptr;
    QLabel *m_solde_compte = nullptr;
    QLabel *m_alerte_solde = nullptr;

    // nuls tant que installer_etiquettes n'a pas ete appelee.
    ServiceEtiquette *m_service_etiquettes = nullptr;
    QListWidget *m_liste_etiquettes = nullptr;
    QPushButton *m_bouton_etiquette = nullptr;
    QLabel *m_aide_etiquettes = nullptr;
    QLabel *m_erreur_etiquette = nullptr;
};

#endif // DIALOGUE_TRANSACTION_H
