// ----------------------------------------------------------------------------
// barre_filtres.h
// Rôle : barre de recherche et de filtres située au-dessus de la liste des opérations.
// La barre recueille les critères; le service applique la recherche textuelle et la page
// décide comment présenter un refus. Les critères avancés peuvent être repliés derrière
// « Filtres · N » tandis que la recherche reste visible. Replier la zone ne réinitialise
// aucun critère actif; le compteur du bouton en indique le nombre.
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

// Résultat de la lecture d'une borne numérique : champ vide, valeur valide ou valeur illisible.
enum class LectureBorne { absente, lisible, illisible };

class BarreFiltres : public QWidget
{
    Q_OBJECT

public:
    // Les services alimentent les listes déroulantes; la barre n'accède pas directement aux
    // dépôts. Le service des étiquettes est facultatif afin de préserver les appelants qui ne
    // utilisent pas ce filtre.
    BarreFiltres(ServiceCompte *comptes, ServiceCategorie *categories,
                 QWidget *parent = nullptr, ServiceEtiquette *etiquettes = nullptr);
    ~BarreFiltres() override;

    // Construire le filtre courant à partir des champs, y compris le texte. Un champ vide ou
    // une case décochée produit une valeur neutre. Si un montant est illisible, emettre_filtre()
    // empêche l'envoi du filtre, affiche une erreur et conserve les lignes actuelles.
    FiltreTransactions filtre() const;

    // Le texte brut de la recherche. Il est deja dans filtre().texte ; cet accesseur reste
    // pour les essais et pour la page quand elle veut le montrer tel quel.
    QString texte() const;

    // Remet tous les champs a zero et efface le message, sans rien annoncer : c'est
    // sur_reinitialiser qui annonce UNE fois (on revient a la liste complete).
    void reinitialiser();
    void filtrer_sur_jour(const QDate &date);

    // Reconstruit les listes deroulantes a partir des services.
    // Idempotente : on peut l'appeler a chaque rechargement de la page. La selection est
    // CONSERVEE par identifiant — un renommage ne fait donc pas perdre le critere — et
    // retombe sur la valeur neutre (« toutes les categories ») si l'identifiant n'existe
    // plus, parce qu'on a supprime la ligne ou reinitialise les donnees.
    // Aucun signal n'est emis : c'est la page qui decide de reappliquer son filtre.
    void rafraichir_listes();

    // « 12 opération(s) affichée(s) sur 46 » : la page fournit les deux nombres.
    void afficher_resume(int visibles, int total);

    // Message sous la barre. La page y met le refus du service ; un message vide
    // l'efface et rend la place au tableau.
    void afficher_erreur(const QString &message);

    // Vrai des qu'un critere s'ecarte de l'etat par defaut. Sert a griser « Reinitialiser »
    // quand il n'y a rien a reinitialiser : un bouton qui ne peut rien faire doit se voir,
    // sinon l'utilisateur le croit casse (constat du 09/12).
    bool a_des_filtres() const;

    // --- les filtres avances se replient ------------------------
    // Créer le bouton « Filtres · N » dans la ligne de recherche et regrouper les critères
    // avancés avec leur message dans un conteneur repliable. L'appel est idempotent : la page
    // l'effectue lorsque la barre est installée; les appels suivants ne modifient rien.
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

    // le compte des operations affichees ne vit plus dans la barre, il est annonce.
    // La barre garde une ligne de moins (23 px) et la page l'affiche a droite de ses boutons.
    void resume_change(const QString &texte);

public slots:
    // Afficher « Filtres · N » lorsque des filtres avancés sont actifs, et « Filtres » sinon.
    // L'infobulle précise l'action du bouton; actualiser son libellé après chaque modification.
    void mettre_a_jour_bouton_filtres();

protected:
    // Entree doit actionner le bouton « Filtres », comme Espace. Un QPushButton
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
    // Centraliser les indicateurs des filtres avancés afin que le bouton et le compteur
    // utilisent la même définition de l'état actif.
    QVector<bool> criteres_avances() const;

    Ui::BarreFiltres *m_ui;
    // « chiffres seulement » sur les deux bornes de montant.
    ChampMontant *m_saisie_montant_min = nullptr;
    ChampMontant *m_saisie_montant_max = nullptr;
    ServiceCompte *m_comptes;
    ServiceCategorie *m_categories;
    // le critere « Etiquette », cree AU CODE (le.ui n'est pas modifie) et pose
    // sur sa propre ligne de la zone repliee. Une ligne de plus, et non un huitieme champ
    // coince dans une ligne deja pleine a 960 x 600.
    ServiceEtiquette *m_etiquettes = nullptr;
    QComboBox *m_liste_etiquettes = nullptr;
    QWidget *m_ligne_etiquette = nullptr;
    // Retarde la recherche pendant la frappe : 4 lettres tapees vite = 1 seule recherche.
    QTimer m_minuterie_texte;
    // Vrai quand le message affiche vient de la barre (montant illisible) et non du
    // service : elle peut alors l'effacer elle-meme sans effacer un refus de.
    bool m_erreur_de_saisie;
    bool m_jour_exact_calendrier = false;

    // le conteneur des deux lignes de criteres, et le bouton qui les commande.
    // Nuls tant que installer_bouton_filtres() n'a pas ete appelee — la barre fonctionne
    // alors exactement comme avant, ce qui laisse les tests existants intacts.
    QWidget *m_zone_filtres_avances = nullptr;
    QPushButton *m_bouton_filtres = nullptr;
};

#endif // BARRE_FILTRES_H
