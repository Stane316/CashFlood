// ---------------------------------------------------------------------------
// champ_montant.h
// Rôle : garantir qu'un champ de montant ne contient QUE des chiffres, et le dire
//        à l'utilisateur quand il tape autre chose.
// Module : correctif C14   Auteur : Stane   Date : 13/12/2026
// Remarque : deux objets, deux responsabilités.
//            - ValidateurMontant : la règle, seule, testable sans fenêtre.
//            - ChampMontant : le branchement sur un QLineEdit + le message affiché.
//            Le dépôt, les services et le formatage ne changent pas : lire_montant()
//            reste l'unique lecture d'un montant (RT-02), ce fichier ne fait que
//            l'empêcher d'avoir à refuser des lettres.
// ---------------------------------------------------------------------------
#ifndef CHAMP_MONTANT_H
#define CHAMP_MONTANT_H

#include <QObject>
#include <QString>
#include <QValidator>

class QLabel;
class QLineEdit;
class QKeyEvent;
class QTimer;

// La règle : un montant s'écrit avec des chiffres et, au plus, des séparateurs de
// milliers. Tout le reste est refusé AVANT d'entrer dans le champ — l'utilisateur ne
// peut donc pas enregistrer « 50O0 » avec une lettre O à la place du zéro.
class ValidateurMontant : public QValidator
{
    Q_OBJECT

public:
    // « autoriser_negatif » : un solde initial peut etre negatif (RM-C2 : un compte peut
    // demarrer a decouvert). Un montant d'operation, un plafond de budget ou une borne de
    // filtre, jamais (RM-T1, RM-B1) : le signe vient du TYPE, pas de la frappe.
    explicit ValidateurMontant(bool autoriser_negatif = false, QObject *parent = nullptr);

    State validate(QString &saisie, int &position) const override;

    // Un caractère admis dans un montant : un chiffre, ou un séparateur de milliers
    // (espace ordinaire, insécable U+00A0, fine insécable U+202F — les trois que
    // formater_montant() peut produire).
    static bool caractere_admis(QChar caractere);

    // Vrai si le texte ne contient que des caractères admis (chaîne vide comprise).
    static bool texte_admis(const QString &texte, bool autoriser_negatif = false);

    // Vrai si le texte ne contient aucun chiffre différent de zéro : « 0 », « 0 000 » et
    // « 000 » sont nuls, « 10 » ne l'est pas. Utilisé pour refuser un montant nul.
    static bool montant_nul(const QString &texte);

private:
    bool m_accepte_negatif = false;
};

// Le branchement : un validateur posé sur le champ, plus un message qui apparaît dès
// qu'un caractère non numérique est refusé.
//
// Installer : ChampMontant::installer(champ, etiquette_message). L'étiquette est celle
// qui existe déjà sous chaque champ (les dialogues en ont une) ; passer nullptr rend le
// refus silencieux, ce qui ne doit servir qu'à un champ dont le message est porté
// ailleurs. L'objet vit aussi longtemps que le champ : il se détruit avec lui.
class ChampMontant : public QObject
{
    Q_OBJECT

public:
    static ChampMontant *installer(QLineEdit *champ, QLabel *message = nullptr,
                                   bool autoriser_negatif = false);

    // Le nombre de caractères refusés depuis l'installation : sert aux tests, et à
    // n'importe quel diagnostic futur.
    int refus() const { return m_refus; }
    bool accepte_negatif() const { return m_accepte_negatif; }

    // Efface le message affiché (remise à zéro d'un formulaire).
    void effacer_message();

signals:
    // Émis une fois par caractère refusé (une frappe, un collage refusé).
    void caractere_refuse(const QString &texte);

protected:
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private:
    ChampMontant(QLineEdit *champ, QLabel *message, bool autoriser_negatif);

    void refuser(QChar caractere);
    void verifier_saisie_collee();
    void surveiller_texte();

    QLineEdit *m_champ = nullptr;
    QLabel *m_message = nullptr;
    bool m_accepte_negatif = false;
    QTimer *m_minuteur = nullptr;
    int m_refus = 0;
};

#endif // CHAMP_MONTANT_H
