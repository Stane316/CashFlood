// ----------------------------------------------------------------------------
// service_parametres.h
// Rôle    : les réglages de l'utilisateur et les règles qui les gouvernent (M5, étape R2).
// Module  : M5 (budgets et réglages)   Auteur : Stane   Date : 01/12/2026
// ----------------------------------------------------------------------------
#ifndef SERVICE_PARAMETRES_H
#define SERVICE_PARAMETRES_H

#include <QObject>

#include "core/modele/resultat.h"

class DepotParametre;

// Les reglages de l'utilisateur et les regles qui les gouvernent. Pour l'instant : le jour de
// debut du "mois" budgetaire (PQ-8 : un seul reglage, global). N'affiche rien (pas de QtWidgets).
class ServiceParametres : public QObject
{
    Q_OBJECT

public:
    // Premier et dernier jour permis. 28 et non 31 : tous les mois ont un 28, donc la periode
    // existe toujours (voir PeriodeBudgetaire). Une enumeration plutot que "static const int" :
    // en C++11, une constante de classe passee par reference (QCOMPARE, par exemple) exige
    // une definition supplementaire dans le .cpp, sinon l'edition de liens echoue.
    enum { JOUR_DEBUT_MIN = 1, JOUR_DEBUT_MAX = 28 };

    explicit ServiceParametres(DepotParametre *depot, QObject *parent = nullptr);

    // Jour (1 a 28) ou commence chaque periode. Vaut 1 (mois calendaire) tant que rien n'est
    // enregistre, et aussi si la valeur enregistree est inexploitable : une base abimee ne
    // doit jamais faire planter l'affichage.
    int jour_debut_mois() const;

    Resultat definir_jour_debut_mois(int jour);

    // BO-4 (10/12) : le mode d'affichage choisi, 0 = clair, 1 = sombre. Regle unique, donc
    // ici et pas dans l'interface : la fenetre ne connait que ces deux valeurs, jamais le nom
    // de la cle ni la table `parametres` (RT-13). Une valeur absente, vide ou illisible rend
    // 0 : le produit s'ouvre en clair sur une base neuve ou abimee, il ne refuse pas de
    // s'ouvrir pour une preference d'affichage.
    enum { MODE_CLAIR = 0, MODE_SOMBRE = 1 };
    int mode_affichage() const;
    Resultat definir_mode_affichage(int mode);

    // --- Sprint 05 (10/12/2026) : la PREFERENCE d'apparence -------------------
    // Deux notions qu'il ne faut pas confondre, et c'est toute la raison de cet enum :
    //   - le MODE APPLIQUE (mode_affichage ci-dessus, 0 ou 1) : ce que l'ecran montre ;
    //   - la PREFERENCE (ici, trois valeurs) : ce que l'utilisateur a CHOISI.
    // « Suivre le systeme » ne se connait pas lui-meme : si l'on n'enregistrait que le mode
    // applique, la preference serait perdue au redemarrage (on rouvrirait fige en clair ou en
    // sombre, et le suivi du systeme serait mort des la premiere fermeture). Elle a donc sa
    // propre cle, `preference_theme`.
    // Pourquoi une seconde cle plutot qu'une troisieme valeur de mode_affichage : le contrat
    // de mode_affichage() est « 0 ou 1, toute autre valeur rend 0 », et il est verrouille par
    // un test existant (definir_mode_affichage(2) doit echouer). Une valeur 2 l'aurait casse.
    // Aucune migration de schema : la table `parametres` est faite pour recevoir des cles.
    enum class PreferenceTheme
    {
        Systeme,
        Clair,
        Sombre
    };
    PreferenceTheme preference_theme() const;
    Resultat definir_preference_theme(PreferenceTheme preference);

    // S09 : preference persistante, conservee lors de la reinitialisation.
    QString comptes_demo() const;
    Resultat definir_comptes_demo(const QString &identifiants);
    QString profil_demo() const;
    Resultat definir_profil_demo(const QString &profil);
    bool premier_lancement_fait() const;
    Resultat definir_premier_lancement_fait(bool fait);

signals:
    // Emis apres chaque modification reussie, jamais apres un echec.
    void parametres_modifies();

private:
    DepotParametre *m_depot;
};

#endif // SERVICE_PARAMETRES_H
