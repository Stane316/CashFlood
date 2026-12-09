// ----------------------------------------------------------------------------
// barre_filtres.h
// Role : la barre de recherche et de filtres au-dessus de la liste des transactions
//        (fiche M6, etapes U1 et U2 ; exigences EX-R1 a EX-R4).
// Module : M6 (recherche et filtres)   Auteur : Stane   Date : 03/12/2026 (lot L7)
// Remarque : depuis le lot L7 (M6-U2), le texte cherche fait partie du FILTRE
//            (FiltreTransactions::texte) : c'est le service qui l'applique, en C++,
//            sans casse ni accents (M6-S1). La barre ne filtre rien elle-meme : elle
//            recueille la saisie, la traduit, et l'annonce. La page decide.
//            Elle ne connait aucun service : le refus d'un filtre (RM-R1) lui est
//            apporte par afficher_erreur(), pour que le message soit le meme partout.
//            SPRINT 03 (10/12) : les trois lignes de criteres se replient derriere un
//            bouton « Filtres · N ». La ligne de recherche reste visible : on cherche
//            souvent, on filtre rarement. Le .ui n'est PAS modifie (critere de sortie du
//            sprint) : le bouton est cree au code, et les deux lignes de criteres plus
//            celle du message sont rassemblees dans un conteneur qu'on masque. Replier
//            ne reinitialise RIEN :
//            les criteres poses continuent de filtrer, et le compteur du bouton le dit.
// ----------------------------------------------------------------------------
#ifndef BARRE_FILTRES_H
#define BARRE_FILTRES_H

#include <QTimer>
#include <QVector>
#include <QWidget>

#include "core/modele/filtre_transactions.h"

class ServiceCategorie;
class ServiceCompte;
class ServiceEtiquette;
class QComboBox;
class QLabel;
class QPushButton;
class ChampMontant;

namespace Ui { class BarreFiltres; }

// Trois cas, parce que trois comportements : un champ vide n'est pas un critere, un champ
// rempli et lisible devient une borne, un champ illisible empeche l'annonce du filtre.
enum class LectureBorne { absente, lisible, illisible };

class BarreFiltres : public QWidget
{
    Q_OBJECT

public:
    // S2c : les services servent a remplir les listes deroulantes (lister()). Aucune
    // requete n'est ecrite ici, et plus aucun depot n'est atteint.
    // Sprint 08 (BO-3) : le service des etiquettes arrive en DERNIER, apres le parent, pour
    // que les appelants existants compilent sans changer une ligne. Nul = pas de critere
    // etiquette (la barre est celle d'avant).
    BarreFiltres(ServiceCompte *comptes, ServiceCategorie *categories,
                 QWidget *parent = nullptr, ServiceEtiquette *etiquettes = nullptr);
    ~BarreFiltres() override;

    // Le filtre courant, TEXTE COMPRIS, construit a partir de l'etat des champs. Un champ
    // vide ou une case decochee donne la valeur NEUTRE du filtre (0, date invalide,
    // TypeFiltre::tous). Un montant illisible n'est pas un critere : il est ignore ici, et
    // c'est emettre_filtre() qui empeche l'emission (le message s'affiche, le tableau reste).
    FiltreTransactions filtre() const;

    // Le texte brut de la recherche. Il est deja dans filtre().texte ; cet accesseur reste
    // pour les essais et pour la page quand elle veut le montrer tel quel.
    QString texte() const;

    // Remet tous les champs a zero et efface le message, sans rien annoncer : c'est
    // sur_reinitialiser() qui annonce UNE fois (EX-R3 : on revient a la liste complete).
    void reinitialiser();
    void filtrer_sur_jour(const QDate &date);

    // Reconstruit les listes deroulantes a partir des services (DEF-FILTRES-01).
    // Idempotente : on peut l'appeler a chaque rechargement de la page. La selection est
    // CONSERVEE par identifiant — un renommage ne fait donc pas perdre le critere — et
    // retombe sur la valeur neutre (« toutes les categories ») si l'identifiant n'existe
    // plus, parce qu'on a supprime la ligne ou reinitialise les donnees (R-17).
    // Aucun signal n'est emis : c'est la page qui decide de reappliquer son filtre.
    void rafraichir_listes();

    // « 12 opération(s) affichée(s) sur 46 » : la page fournit les deux nombres.
    void afficher_resume(int visibles, int total);

    // Message sous la barre. La page y met le refus du service (RM-R1) ; un message vide
    // l'efface et rend la place au tableau.
    void afficher_erreur(const QString &message);

    // Vrai des qu'un critere s'ecarte de l'etat par defaut. Sert a griser « Reinitialiser »
    // quand il n'y a rien a reinitialiser : un bouton qui ne peut rien faire doit se voir,
    // sinon l'utilisateur le croit casse (constat du 09/12).
    bool a_des_filtres() const;

    // --- Sprint 03 : les filtres avances se replient ------------------------
    // Cree le bouton « Filtres · N » dans la ligne de recherche (a gauche de
    // « Reinitialiser ») et rassemble les deux lignes de criteres — listes et montants —
    // plus celle du message dans UN conteneur, seul objet a masquer. Idempotente : le constructeur ne l'appelle
    // pas, la page le fait quand la barre est en place, et un second appel ne fait rien.
    // Le .ui reste intact : c'est le critere de sortie du sprint, et il est verifie par
    // `git diff` (aucun .ui dans le patch).
    void installer_bouton_filtres();

    bool filtres_avances_visibles() const;
    // Ouvre ou referme la zone des criteres. Ne touche AUCUNE valeur : replier n'efface
    // pas un filtre, sinon le tableau changerait sans qu'on ait rien demande.
    void definir_filtres_avances_visibles(bool visibles);

    // Combien de criteres AVANCES sont poses (compte, categorie, type, deux dates, deux
    // montants). Le texte n'en est pas un : il est toujours visible, donc il n'a rien a
    // faire dans un compteur qui sert a dire ce qui est cache. Ce compte NE REDEFINIT PAS
    // ce qu'est un filtre : il lit le meme vecteur que a_des_filtres() (criteres_avances()),
    // pour que le libelle du bouton et l'etat de « Reinitialiser » ne puissent pas diverger.
    int nombre_criteres_avances() const;

    // Le bouton, pour la recette et les tests (comme le dock expose element_marque).
    QPushButton *bouton_filtres() const;

signals:
    // Emis quand la saisie est LISIBLE et a change : apres la pause de frappe pour le
    // texte, tout de suite pour le reste. Jamais quand un montant n'est pas un nombre.
    void filtre_modifie();

    // S8b : le compte des operations affichees ne vit plus dans la barre, il est annonce.
    // La barre garde une ligne de moins (23 px) et la page l'affiche a droite de ses boutons.
    void resume_change(const QString &texte);

public slots:
    // Remet le libelle du bouton en accord avec l'etat : « Filtres · N » des qu'un critere
    // avance est pose, « Filtres » sinon, et une infobulle qui dit ce que le clic FERA.
    // Appelee apres chaque geste qui peut changer un critere, et par definir_...().
    void mettre_a_jour_bouton_filtres();

protected:
    // Sprint 03 : Entree doit actionner le bouton « Filtres », comme Espace. Un QPushButton
    // ne repond a Entree que s'il est le bouton par defaut d'un QDialog ; la barre n'en est
    // pas un. La recette demande les deux touches, on les donne.
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private slots:
    void sur_texte_modifie();
    void sur_critere_modifie();
    void sur_reinitialiser();
    void sur_ce_mois();
    void sur_mois_dernier();
    // Le seul endroit qui emet : il arrete la minuterie, relit les champs, et refuse
    // d'annoncer un filtre dont un montant est illisible.
    void emettre_filtre();

private:
    // Ajoute les entrees aux trois listes. Ne les vide pas : c'est rafraichir_listes()
    // qui vide avant d'appeler, et le constructeur qui part de listes neuves.
    void remplir_listes();
    void activer_dates();
    // Lit un champ de montant : ABSENTE (champ vide), LISIBLE, ou ILLISIBLE.
    LectureBorne lire_borne(const QString &texte, qint64 *valeur) const;
    // Construit le filtre a partir des champs. Rend false (avec *erreur) si un montant
    // est illisible : dans ce cas rien n'est annonce et le tableau garde son contenu.
    bool lire_filtre(FiltreTransactions *filtre, QString *erreur) const;
    // Les sept criteres avances, un drapeau par critere. UNE definition, lue par
    // a_des_filtres() ET par nombre_criteres_avances() : deux compteurs ecrits a deux
    // endroits finissent toujours par se contredire (lecon du dock, correctif 11).
    QVector<bool> criteres_avances() const;

    Ui::BarreFiltres *m_ui;
    // C14 : « chiffres seulement » sur les deux bornes de montant.
    ChampMontant *m_saisie_montant_min = nullptr;
    ChampMontant *m_saisie_montant_max = nullptr;
    ServiceCompte *m_comptes;
    ServiceCategorie *m_categories;
    // Sprint 08 : le critere « Etiquette », cree AU CODE (le .ui n'est pas modifie) et pose
    // sur sa propre ligne de la zone repliee. Une ligne de plus, et non un huitieme champ
    // coince dans une ligne deja pleine a 960 x 600.
    ServiceEtiquette *m_etiquettes = nullptr;
    QComboBox *m_liste_etiquettes = nullptr;
    QWidget *m_ligne_etiquette = nullptr;
    // Retarde la recherche pendant la frappe : 4 lettres tapees vite = 1 seule recherche.
    QTimer m_minuterie_texte;
    // Vrai quand le message affiche vient de la barre (montant illisible) et non du
    // service : elle peut alors l'effacer elle-meme sans effacer un refus de RM-R1.
    bool m_erreur_de_saisie;
    bool m_jour_exact_calendrier = false;

    // Sprint 03 : le conteneur des deux lignes de criteres, et le bouton qui les commande.
    // Nuls tant que installer_bouton_filtres() n'a pas ete appelee — la barre fonctionne
    // alors exactement comme avant, ce qui laisse les tests existants intacts.
    QWidget *m_zone_filtres_avances = nullptr;
    QPushButton *m_bouton_filtres = nullptr;
};

#endif // BARRE_FILTRES_H
