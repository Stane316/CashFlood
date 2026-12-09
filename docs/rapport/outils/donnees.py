# -*- coding: utf-8 -*-
"""Les données du rapport final : tout ce qui est cité, vérifiable, et vérifié.

Aucune de ces tables n'est décorative : chacune est la source d'une phrase du rapport.
Les chiffres viennent de `develop` = `13c33b5` (38 demandes de fusion, 112 commits).
"""

# ---------------------------------------------------------------- identité du projet

PROJET = {
    "titre": "Ca$hfl00d",
    "sous_titre": "Rapport final — gestion de finances personnelles en Qt",
    "groupe": "Groupe 16 — IFRI/UAC",
    "version": "0.7 (MVP)",
    "depot": "github.com/Stane316/Cashflood",
    "base": "develop = 13c33b5 (38 demandes de fusion, 112 commits)",
    "date": "7 décembre 2026",
    "remise": "11 décembre 2026",
    "redaction": "Stane (structure, architecture, annexes) et Flavia (chapitres fonctionnels)",
}

CHIFFRES = [
    ("5", "fonctionnalités du MVP,\ntoutes livrées"),
    ("423", "tests automatiques,\n0 échec"),
    ("23/26", "lignes de recette\nréussies"),
    ("0", "erreur au contrôle\nqualité (311 avert.)"),
]

# ---------------------------------------------------------------- contraintes

CONTRAINTES = [
    ("Qt 5.12.12, kit MinGW", "la version du professeur ; l'application doit compiler chez lui",
     "respectée — le code n'utilise aucune API postérieure à 5.12"),
    ("SQLite, module Qt Sql", "base locale, sans serveur",
     "respectée — 6 tables, 4 index, clés étrangères actives"),
    ("Aucune connexion réseau", "le projet doit fonctionner hors ligne",
     "respectée — aucune classe réseau dans le dépôt"),
    ("Franc CFA, montants sans centimes", "pas d'arrondi flottant",
     "respectée — tous les montants sont des entiers"),
    ("Aucun chemin absolu", "le correcteur clone et compile",
     "respectée — QStandardPaths partout, `grep` vide"),
    ("0 avertissement de compilation", "exigence EX-Q1",
     "respectée — 0 erreur, 0 avertissement sur une reconstruction complète"),
    ("Ni .pro.user, ni dossier de compilation versionnés", "hygiène du dépôt",
     "respectée — .gitignore vérifié à chaque lot"),
    ("Remise par une seule personne, en une fois", "consigne d'atelier",
     "respectée — le dépôt est prêt, le lot de remise est décrit en annexe G"),
]

# ---------------------------------------------------------------- architecture

COUCHES = [
    ("Modèle", "8 classes", "src/core/modele",
     "Compte, Catégorie, Transaction, Budget, TypeTransaction, Resultat, PériodeBudgetaire, "
     "ProgressionBudget, FiltreTransactions",
     "des structures de données pures : aucun accès à la base, aucune fenêtre"),
    ("Données", "6 dépôts + 1", "src/core/donnees",
     "GestionnaireBase, DepotCompte, DepotCategorie, DepotTransaction, DepotBudget, "
     "DepotParametre",
     "le SQL est écrit ici et nulle part ailleurs"),
    ("Services", "6 services", "src/core/services",
     "ServiceCompte, ServiceCategorie, ServiceTransaction, ServiceBudget, ServiceDonnees, "
     "ServiceParametres",
     "les règles, les refus, les messages : c'est ici qu'on décide, pas dans l'interface"),
    ("Interface", "5 pages, 9 dialogues", "src/ui",
     "FenetrePrincipale, 5 pages, 9 dialogues, 3 modèles de vue, BarreFiltres, thème, icônes",
     "aucun calcul : elle affiche ce qu'un service lui donne"),
]

TABLES_BDD = [
    ("comptes", "id, nom (unique), solde_initial, ordre", "un compte = un portefeuille ; l'ordre est "
                                                          "persisté, c'est EX-C3"),
    ("categories", "id, nom (unique), protegee", "9 catégories au premier lancement ; « Divers » est "
                                                 "protégée : elle ne se supprime pas"),
    ("transactions", "id, compte_id, categorie_id, type, montant, date, description",
     "le cœur : deux clés étrangères, un montant entier strictement positif, un type"),
    ("budgets", "id, nom, montant", "un plafond de dépenses"),
    ("budget_categories", "budget_id, categorie_id", "un budget couvre une ou plusieurs catégories "
                                                     "(décision DO-6) : c'est la table de liaison"),
    ("parametres", "cle, valeur", "un réglage global : le jour de début de période (DO-5)"),
]

FLUX = [
    ("Saisir une transaction",
     "DialogueTransaction → ServiceTransaction::ajouter() → DepotTransaction::inserer() → SQLite",
     "la validation est dans le service, jamais dans le dialogue : c'est ce qui la rend testable"),
    ("Supprimer un compte qui a des opérations",
     "DialogueSuppressionCompte → ServiceCompte::supprimer() → transaction SQL (opérations puis compte)",
     "tout ou rien : une suppression interrompue ne laisse pas d'opérations orphelines"),
    ("Supprimer une catégorie utilisée",
     "DialogueSuppressionCategorie → ServiceCategorie::supprimer() → réaffectation vers « Divers »",
     "une seule opération atomique : aucune transaction n'est perdue (EX-B1, DO-2)"),
    ("Réinitialiser les données",
     "DialogueReinitialisation → ServiceDonnees::reinitialiser() → sauvegarde éventuelle → vider → "
     "recréer le jeu de départ",
     "si la sauvegarde échoue, rien n'est effacé : c'est le message « Rien n'a été effacé » (R-19)"),
    ("Rechercher et filtrer",
     "BarreFiltres → ProxyTransactions → ModeleTransactions",
     "le filtrage est fait par un proxy Qt, pas par une requête SQL : il reste instantané"),
]

# ---------------------------------------------------------------- exigences

EXIGENCES = [
    {
        "bloc": "EX-T", "titre": "Gestion des transactions",
        "intro": "C'est le cœur de l'application : sans transaction, un compte n'a qu'un solde initial "
                 "et un budget n'a rien à mesurer.",
        "items": [
            ("EX-T1", "Créer une transaction (montant, date, catégorie, description, compte, type)",
             "Le dialogue demande les six informations, refuse un montant vide ou nul, puis le service "
             "vérifie que le compte et la catégorie existent avant d'insérer. La ligne apparaît dans le "
             "tableau et les soldes sont recalculés dans la même passe.",
             "`dialogue_transaction.cpp`, `service_transaction.cpp` (ajouter), `depot_transaction.cpp`",
             "23 cas dans `test_service_transaction.cpp`, 32 dans `test_depot_transaction.cpp`, "
             "recette R-26, capture `annexe_dialogue_transaction.png`"),
            ("EX-T2", "Modifier une transaction",
             "Le même dialogue s'ouvre pré-rempli. L'ancienne valeur n'est plus nulle part : l'UPDATE "
             "est ciblé sur l'identifiant, et le tableau est rechargé depuis la base.",
             "`dialogue_transaction.cpp` (mode édition), `service_transaction.cpp` (modifier)",
             "cas de modification dans `test_service_transaction.cpp`, recette R-26"),
            ("EX-T3", "Supprimer une transaction",
             "Une confirmation nomme la ligne (« 12 000 F · Alimentation · 05/12 »), puis la suppression "
             "recalcule les soldes et la progression des budgets.",
             "`page_transactions.cpp`, `service_transaction.cpp` (supprimer)",
             "cas de suppression dans `test_service_transaction.cpp`, recette R-26"),
            ("EX-T4", "Catégoriser chaque transaction",
             "La catégorie est obligatoire (la liste ne propose que des catégories existantes) et le "
             "changement de catégorie passe par la modification, avec la même validation.",
             "`dialogue_transaction.cpp`, contrainte `categorie_id NOT NULL` + clé étrangère",
             "`test_gestionnaire_base.cpp` (clés étrangères), `test_depot_transaction.cpp`, R-13"),
            ("EX-T5", "Validation des saisies",
             "Montant non numérique, montant nul, date invalide, catégorie absente : quatre refus, "
             "quatre messages numérotés, et **rien n'est enregistré** — le service renvoie un `Resultat` "
             "en échec, le dialogue reste ouvert avec le texte saisi.",
             "`service_transaction.cpp`, `formatage_montant.cpp`, `resultat.cpp`",
             "11 cas dans `test_formatage_montant.cpp`, `test_resultat.cpp`, capture "
             "`annexe_refus_sans_compte.png`"),
        ],
    },
    {
        "bloc": "EX-C", "titre": "Gestion des comptes",
        "intro": "Le compte est la première chose qu'on crée : c'est lui qui porte le solde et qui "
                 "ordonne les colonnes de la page Transactions.",
        "items": [
            ("EX-C1", "Créer un compte (nom, solde initial)",
             "Un nom obligatoire, unique, sans espace superflu ; un solde initial entier, qui peut "
             "être positif, nul ou négatif — l'application autorise le découvert (RM-C2, PQ-3) et "
             "l'affiche en rouge. Le compte apparaît immédiatement dans la liste et dans les "
             "formulaires.",
             "`service_compte.cpp` (RM-C1), `depot_compte.cpp`, `dialogue_compte.cpp`",
             "25 cas dans `test_service_compte.cpp`, 20 dans `test_depot_compte.cpp`, R-06, capture "
             "`annexe_dialogue_compte.png`"),
            ("EX-C2", "Modifier un compte",
             "Le nouveau nom s'affiche partout : liste, tableau des transactions, formulaire de saisie. "
             "Le filtre de la page Transactions, lui, garde l'ancien nom — c'est `DEF-FILTRES-01`, "
             "déclaré en § 6.4.",
             "`service_compte.cpp` (renommer), `page_comptes.cpp`, `page_transactions.cpp`",
             "cas de renommage dans `test_service_compte.cpp`, recette **R-10 : FAIL** (voir § 6.4)"),
            ("EX-C3", "Réorganiser les comptes",
             "Deux boutons (monter, descendre) échangent la colonne `ordre` dans une transaction SQL : "
             "l'ordre choisi survit au redémarrage.",
             "`service_compte.cpp` (monter, descendre), colonne `ordre` de la table `comptes`",
             "cas d'ordre dans `test_service_compte.cpp` et `test_depot_compte.cpp`, recette R-08"),
            ("EX-C4", "Supprimer un compte",
             "Compte vide : une confirmation simple suffit. Compte qui contient des opérations : il "
             "faut saisir **son nom**, et le dialogue annonce combien d'opérations disparaissent "
             "(« Il contient 1 transaction : elle sera supprimée avec lui »).",
             "`service_compte.cpp` (supprimer), `dialogue_suppression_compte.cpp`",
             "cas de suppression dans `test_service_compte.cpp`, recette **R-12**, capture "
             "`annexe_suppression_compte.png`"),
            ("EX-C5", "Solde d'un compte",
             "solde = solde initial + revenus − dépenses, recalculé après chaque opération. Un solde "
             "négatif est autorisé et affiché en rouge (décision PQ-3), sans blocage. Depuis le "
             "correctif C13, ce solde est aussi rappelé dans le dialogue de transaction, dès qu'on "
             "choisit le compte : la dépense est signalée en rouge si elle rend le solde négatif, et "
             "reste enregistrable.",
             "`service_compte.cpp` (solde), `modele_comptes`, thème `theme.cpp`",
             "cas de solde dans `test_service_compte.cpp`, recette R-08, capture `02_comptes_vide.png`"),
        ],
    },
    {
        "bloc": "EX-B", "titre": "Budgets et catégories",
        "intro": "Deux fonctionnalités liées : les budgets mesurent la consommation des catégories sur "
                 "une période, et une catégorie ne disparaît jamais avec ses opérations.",
        "items": [
            ("EX-B1", "Gérer les catégories (créer, renommer, supprimer)",
             "Création et renommage libres; suppression d'une catégorie utilisée : ses opérations sont "
             "déplacées vers « Divers » dans une seule transaction, après un message qui dit combien. "
             "« Divers » est protégée et refuse la suppression.",
             "`service_categorie.cpp`, `depot_categorie.cpp`, `dialogue_suppression_categorie.cpp`",
             "32 cas dans `test_service_categorie.cpp`, 25 dans `test_depot_categorie.cpp`, recette "
             "**R-13** et R-11, capture `05_categories.png`"),
            ("EX-B2", "Définir un plafond pour une ou plusieurs catégories",
             "Un budget a un nom, un montant, et une ou plusieurs catégories : c'est la table "
             "`budget_categories` qui porte le lien (décision DO-6).",
             "`dialogue_budget.cpp`, `service_budget.cpp`, table `budget_categories`",
             "30 cas dans `test_service_budget.cpp`, 17 dans `test_depot_budget.cpp`, capture "
             "`04_budgets.png`"),
            ("EX-B3", "Suivre un budget",
             "Pour chaque budget : le plafond, le dépensé, le reste et le pourcentage, calculés sur la "
             "période en cours (le mois démarre au jour choisi, décision DO-5).",
             "`progression_budget.cpp`, `periode_budgetaire.cpp`, `page_budgets.cpp`",
             "7 cas dans `test_progression_budget.cpp`, 11 dans `test_periode_budgetaire.cpp`, recette "
             "R-14, capture `04_budgets.png`"),
            ("EX-B4", "Signaler le dépassement",
             "Au-delà de 100 %, le pourcentage et la barre passent en rouge ; un seuil d'alerte est "
             "marqué dès 80 %. La couleur ne porte jamais l'information seule : le texte dit "
             "« dépassé de 2 500 F ».",
             "`progression_budget.cpp` (etat), `page_budgets.cpp`, `theme.cpp`",
             "cas de dépassement dans `test_progression_budget.cpp`, capture `04_budgets.png`"),
            ("EX-B5", "Modifier ou supprimer un budget",
             "Les deux gestes persistent : après redémarrage, le budget modifié garde son nouveau "
             "montant, et un budget supprimé ne revient pas.",
             "`service_budget.cpp` (modifier, supprimer), `page_budgets.cpp`",
             "cas de modification et de suppression dans `test_service_budget.cpp`, recette R-14"),
        ],
    },
    {
        "bloc": "EX-R", "titre": "Recherche et filtrage",
        "intro": "C'est le bloc le plus fragile du projet — et celui où la recette a trouvé le défaut. "
                 "Le filtrage lui-même fonctionne ; c'est la **liste des valeurs proposées** qui ne se "
                 "met pas à jour.",
        "items": [
            ("EX-R1", "Recherche par texte, sans tenir compte de la casse",
             "La recherche ignore la casse **et les accents** (« cafe » trouve « café ») : les deux "
             "textes sont normalisés avant comparaison (décision PQ-1).",
             "`filtre_transactions.cpp`, `texte.cpp` (normaliser)",
             "13 cas dans `test_texte_recherche.cpp`, 10 dans `test_filtre_transactions.cpp`"),
            ("EX-R2", "Filtres combinables : compte, catégorie, type, dates, montants",
             "Les cinq filtres se combinent en ET logique et s'appliquent instantanément. **Réserve** : "
             "les listes déroulantes de comptes et de catégories sont construites **une seule fois**, au "
             "démarrage (`barre_filtres.cpp:47`) ; une création ou un renommage postérieur ne s'y voit "
             "qu'après relance. C'est `DEF-FILTRES-01`, gravité haute, déclaré et **non corrigé**.",
             "`barre_filtres.cpp`, `proxy_transactions.cpp`, `filtre_transactions.cpp`",
             "10 cas dans `test_filtre_transactions.cpp` (le filtrage), recette **R-10, R-11, R-17 : "
             "FAIL** — statut **partielle**"),
            ("EX-R3", "Réinitialiser les filtres",
             "Un bouton remet tous les critères à zéro et rend la liste complète ; la recherche "
             "textuelle est vidée en même temps.",
             "`barre_filtres.cpp` (reinitialiser), `page_transactions.cpp`",
             "cas de réinitialisation dans `test_filtre_transactions.cpp`, recette R-26"),
            ("EX-R4", "Cohérence de la liste après ajout, modification ou suppression",
             "Le filtre actif reste appliqué quand les données changent : ajouter une opération qui ne "
             "correspond pas au filtre ne la fait pas apparaître, et en modifier une la fait sortir de "
             "la liste si elle n'y répond plus.",
             "`proxy_transactions.cpp` (filtrage dynamique), `modele_transactions.cpp`",
             "10 cas dans `test_filtre_transactions.cpp`, recette R-13 (filtres à jour après "
             "suppression d'une catégorie)"),
        ],
    },
    {
        "bloc": "EX-D", "titre": "Réinitialisation des données",
        "intro": "Une fonction à un seul bouton, mais trois façons de perdre les données de quelqu'un : "
                 "il faut donc une double confirmation, une sauvegarde facultative, et un état initial "
                 "défini.",
        "items": [
            ("EX-D1", "Tout effacer, avec double confirmation",
             "Le dialogue résume ce qui va disparaître (2 comptes, 5 transactions, 2 budgets), propose "
             "une sauvegarde, exige la destination du fichier, et n'active le bouton rouge que si "
             "l'utilisateur a tapé **EFFACER**. La base est vidée sans redémarrer l'application.",
             "`dialogue_reinitialisation.cpp`, `sauvegarde_base.cpp`, `service_donnees.cpp`",
             "30 cas dans `test_service_donnees.cpp`, recette **R-15** et **R-16**, capture "
             "`07_reinitialisation.png`"),
            ("EX-D2", "État initial défini",
             "Après réinitialisation, l'application est utilisable tout de suite : les 9 catégories par "
             "défaut sont recréées, le jour de début de période est conservé (ce n'est pas une donnée "
             "métier), et le compte de départ est recréé automatiquement.",
             "`service_donnees.cpp` (recreer_jeu_de_depart), `gestionnaire_base.cpp` (schema)",
             "recette **R-18** et **R-21**, capture `annexe_apres_reinitialisation.png`"),
            ("EX-D3", "Sans plantage, même deux fois de suite",
             "Réinitialiser une base déjà vide ne produit ni erreur ni message : le service vérifie "
             "l'état avant d'agir. Deux réinitialisations consécutives donnent exactement le même "
             "résultat.",
             "`service_donnees.cpp`, transaction SQL de `GestionnaireBase`",
             "cas dans `test_service_donnees.cpp`, recette **R-20**"),
        ],
    },
    {
        "bloc": "EX-Q", "titre": "Exigences transverses",
        "intro": "Elles ne se voient pas à l'écran, mais ce sont elles qui font la différence entre un "
                 "projet qui marche chez son auteur et un projet qui marche chez le correcteur.",
        "items": [
            ("EX-Q1", "Compiler sur Qt 5.12.12 sans avertissement",
             "Une reconstruction complète depuis un dossier neuf donne **0 erreur, 0 avertissement**, "
             "et les 423 tests passent.",
             "`Cashflood.pro`, `core.pri`, `ui.pri`, `tests/tests.pro`",
             "reconstruction complète du 07/12 ; `controle_qualite.py` : 0 ERREUR"),
            ("EX-Q2", "Démarrer sans fichier préexistant",
             "Au premier lancement, `GestionnaireBase` crée le fichier, le schéma (version 3), les "
             "4 index et les 9 catégories par défaut, dans un dossier accessible en écriture.",
             "`gestionnaire_base.cpp` (ouvrir, creer_schema), `QStandardPaths`",
             "recette **R-01** (barre d'état : chemin + schéma v3 + 0 compte), R-08 (même chemin après "
             "relance)"),
            ("EX-Q3", "Aucun chemin absolu vers une machine de l'équipe",
             "Tous les chemins passent par `QStandardPaths` ; la recherche de `C:/`, `/home` et "
             "`/Users` dans le dépôt ne remonte rien.",
             "`gestionnaire_base.cpp`, `sauvegarde_base.cpp`",
             "`grep -rn \"C:/\\|/home\\|/Users\" src/ tests/` : aucun résultat ; R-01 sous Linux et "
             "sous Windows donnent deux chemins différents, tous deux corrects"),
            ("EX-Q4", "Données cohérentes",
             "Clés étrangères activées à chaque ouverture, montants en entiers, aucun arrondi, aucune "
             "transaction orpheline (le schéma les interdit).",
             "`gestionnaire_base.cpp` (`PRAGMA foreign_keys = ON`), schéma SQL",
             "27 cas dans `test_gestionnaire_base.cpp`, `test_depot_transaction.cpp`"),
            ("EX-Q5", "Interface utilisable",
             "Cinq pages, un état vide explicite quand il n'y a rien à montrer, des messages d'erreur "
             "en français qui disent quoi faire, un redimensionnement propre jusqu'à 760 px de large.",
             "`fenetre_principale.cpp`, les 5 pages, `retours.cpp`, `theme.cpp`",
             "**23 PASS sur 26** à la recette R-01 à R-26, R-25 (redimensionnement), 9 captures — "
             "réserve : les filtres (§ 6.4)"),
            ("EX-Q6", "Code lisible, conventions respectées",
             "Les conventions du dossier 03 sont appliquées : identifiants en français sans accent, "
             "booléens en forme interrogative, en-tête dans chaque fichier, une fonction = une idée.",
             "138 fichiers contrôlés par `outils/controle_qualite.py`",
             "**0 ERREUR, 311 AVERT**, dont **2 constats justifiés par écrit** (`TR-01`, `NOM-05`)"),
        ],
    },
]

# ---------------------------------------------------------------- décisions

DECISIONS = [
    ("DO-1", "Que devient un compte qui contient des transactions ?",
     "Suppression autorisée, mais il faut saisir le nom du compte ; le dialogue annonce le nombre "
     "d'opérations emportées, et la suppression est atomique.",
     "Une suppression accidentelle devient impossible sans être pénible ; un compte vide se supprime "
     "en un clic.",
     "`service_compte.cpp`, `dialogue_suppression_compte.cpp`, recette R-12"),
    ("DO-2", "Que devient une catégorie utilisée qu'on supprime ?",
     "Ses opérations sont réaffectées à « Divers » dans **une seule** transaction SQL ; un message "
     "dit combien d'opérations changent de catégorie. « Divers » est protégée.",
     "Aucune transaction n'est jamais perdue : c'est la règle du module M3.",
     "`service_categorie.cpp`, `dialogue_suppression_categorie.cpp`, recette R-13"),
    ("DO-3", "Sauvegarde avant réinitialisation ?",
     "Proposée, cochée par défaut, avec choix de la destination. Si la sauvegarde échoue, **rien "
     "n'est effacé** et le message le dit.",
     "Une erreur de clic ne peut pas être irréversible.",
     "`dialogue_reinitialisation.cpp`, `sauvegarde_base.cpp`, recettes R-16 et R-19"),
    ("DO-4", "Montant signé, ou montant + type ?",
     "Montant strictement positif + un type (`revenu` ou `dépense`) : la base refuse un montant nul "
     "ou négatif.",
     "Un montant négatif saisi dans un champ « dépense » est une erreur d'utilisateur, pas une donnée.",
     "`type_transaction.h`, `transaction.h`, `test_entites.cpp`"),
    ("DO-5", "Période des budgets : mensuelle seule ou périodes libres ?",
     "Mensuelle, avec un **jour de début global** réglable (le mois peut commencer le 15 ou le 25) : "
     "un seul réglage, dans la page Réglages.",
     "C'est le besoin réel d'un salarié payé en fin de mois, sans complexifier la saisie.",
     "`periode_budgetaire.cpp`, table `parametres`, `page_reglages.cpp`, recettes R-14 et R-21"),
    ("DO-6", "Un budget peut-il couvrir plusieurs catégories ?",
     "Oui : table de liaison `budget_categories`. Le sujet le permettait, le besoin est réel "
     "(« Alimentation + Transport »).",
     "Un seul budget pour le quotidien au lieu de quatre budgets à surveiller séparément.",
     "`service_budget.cpp`, schéma SQL, `test_service_budget.cpp`"),
    ("DO-7", "Quels bonus retenir ?",
     "Aucun avant le gel du MVP. La règle d'équipe est écrite : *un bonus mal fait coûte plus qu'il "
     "ne rapporte*, et il ne doit jamais retarder le gel.",
     "Le socle valait plus que cinq bonus fragiles ; les bonus se jouent maintenant, sur un MVP gelé.",
     "`src/bonus/` est vide et le restera jusqu'au gel (étiquette `mvp-gele`)"),
    ("DO-8", "Vidéo de démonstration ?",
     "À faire après le gel, sur la version définitive : elle doit montrer le parcours réel, pas un "
     "scénario préparé.",
     "Elle rehausse la production sans rien changer au code.",
     "Reste à faire — inscrit au plan des derniers jours (§ 10.4)"),
]

# ---------------------------------------------------------------- écarts

ECARTS = [
    ("Bandeau « Aucun compte » remplacé par un état vide",
     "Le bandeau jaune en haut de trois pages (fiche M8) est devenu un état vide sur la page "
     "concernée : il ne s'affiche que là où il y a quelque chose à dire.",
     "L'état vide dit la même chose, au bon endroit, et propose l'action. Le comportement attendu "
     "par la recette est conservé (R-04 à R-07 : PASS).",
     "Consigné, non corrigé"),
    ("« Budgets → Paramètres » devenu la page Réglages",
     "Le jour de début de période est un réglage global : il a maintenant sa page (5e entrée).",
     "Le réglage est plus visible et concerne aussi la page Transactions. R-14 et R-21 notent la "
     "nouvelle forme.",
     "Consigné, non corrigé"),
    ("Base inaccessible : une page, plus une boîte",
     "La fiche attendait une boîte d'erreur et aucune fenêtre ; l'application ouvre une page qui "
     "explique la cause et le chemin essayé.",
     "La fiche s'est trompée dans le bon sens : l'utilisateur comprend au lieu de subir.",
     "Consigné, R-24 : PASS"),
    ("Menu Édition ajouté",
     "Trois menus (Fichier, Édition, Aide) au lieu de deux.",
     "Les raccourcis courants (copier, coller, tout sélectionner) sont attendus dans une application "
     "de bureau.",
     "Consigné, R-02 : PASS"),
    ("Cinq entrées de navigation au lieu de quatre",
     "La page Transactions s'ajoute aux quatre pages prévues, et la navigation latérale est un "
     "composant.",
     "Sans elle, l'application n'a pas d'écran de consultation.",
     "Consigné, R-02 : PASS"),
    ("Tableau des budgets qui défile horizontalement",
     "Sept colonnes dans 1 100 px de large, alors que la barre latérale en mange 220.",
     "Défaut de conception assumé : il est corrigé par le lot de design (§ 10.3), pas par un "
     "bricolage de largeurs.",
     "Consigné, non corrigé"),
    ("Barre de filtres jamais rafraîchie",
     "`BarreFiltres::remplir_listes()` n'est appelée qu'au constructeur.",
     "Défaut réel, gravité haute, trouvé par la recette : `DEF-FILTRES-01` (§ 6.4).",
     "Registre + lot de correction proposé"),
    ("Fiche M8 écrite avant les pages Réglages et l'état vide",
     "Huit lignes de la fiche décrivent l'application d'avant deux lots.",
     "Les juger à la lettre aurait donné huit FAIL qui n'en sont pas ; le tableau complet est en tête "
     "de la grille de recette.",
     "Consigné, fiche non réécrite"),
]

# ---------------------------------------------------------------- recette

RECETTE = {
    "01": ("R-01", "Lancer l'application sur une base neuve", "PASS",
           "Barre d'état : chemin de la base, schéma v3, 0 compte. Le fichier existe."),
    "02": ("R-02", "Regarder la fenêtre", "PASS",
           "Titre « Ca$hfl00d — gestion de budget », menus Fichier / Édition / Aide, 5 entrées."),
    "03": ("R-03", "Observer la page affichée au lancement", "PASS",
           "« Mes comptes » est sélectionnée, son titre s'affiche."),
    "04": ("R-04", "Base sans compte : visiter les 5 pages", "PASS",
           "État vide sur Mes comptes ; les 4 autres pages s'affichent sans erreur."),
    "05": ("R-05", "Cliquer le bouton de l'état vide", "PASS",
           "Le dialogue « Nouveau compte » s'ouvre, on reste sur la page."),
    "06": ("R-06", "Créer un compte (10 000), revenir sur Transactions", "PASS",
           "L'état vide a disparu, le compte est proposé. 1 compte en barre d'état."),
    "07": ("R-07", "Supprimer le dernier compte", "PASS",
           "Confirmation par le nom, état vide revenu, 0 compte."),
    "08": ("R-08", "Créer, quitter par Ctrl+Q, relancer", "PASS",
           "Compte, transaction et solde juste sont là ; même chemin de base."),
    "09": ("R-09", "Fichier → Sauvegarder la base…", "PASS",
           "Le fichier est écrit ; l'annulation du sélecteur n'affiche aucun message."),
    "10": ("R-10", "Renommer un compte", "FAIL",
           "Le tableau affiche « Courant renommé », le filtre garde « Courant »."),
    "11": ("R-11", "Renommer une catégorie", "FAIL",
           "Le filtre des catégories garde les 9 noms d'origine."),
    "12": ("R-12", "Supprimer un compte qui a des transactions", "PASS",
           "« Il contient 1 transaction : elle sera supprimée avec lui »."),
    "13": ("R-13", "Supprimer une catégorie utilisée", "PASS",
           "« L'opération rangée dans cette catégorie sera déplacée vers « Divers » »."),
    "14": ("R-14", "Changer le jour de début de période", "PASS",
           "Période recalculée à l'écran, aperçu de la page Réglages mis à jour."),
    "15": ("R-15", "Réinitialiser, puis Annuler", "PASS",
           "Rien ne change : 2 comptes et 5 transactions toujours là."),
    "16": ("R-16", "Réinitialiser avec sauvegarde", "PASS",
           "Le bouton rouge ne s'active qu'avec le mot EFFACER et une destination ; pages vides ; "
           "« Vos données ont été effacées. »"),
    "17": ("R-17", "Filtre de catégorie après réinitialisation", "FAIL",
           "Le filtre reste sur la catégorie choisie au lieu de « Toutes les catégories »."),
    "18": ("R-18", "Après réinitialisation : recréer des données", "PASS",
           "Tout fonctionne ; les 9 catégories par défaut sont présentes."),
    "19": ("R-19", "Réinitialiser sans sauvegarde, puis forcer un échec", "PASS",
           "« Rien n'a été effacé », données intactes, « Effacer sans sauvegarde » proposé."),
    "20": ("R-20", "Réinitialiser deux fois de suite", "PASS",
           "Aucune erreur, aucune fenêtre ; le second passage est identique."),
    "21": ("R-21", "Jour de période après réinitialisation", "PASS",
           "Il est conservé : les paramètres ne sont pas des données."),
    "22": ("R-22", "Aide → À propos", "PASS",
           "« Groupe 16 — IFRI/UAC — version 0.7 (MVP) » et la version de Qt."),
    "23": ("R-23", "Quitter par le menu et par Ctrl+Q", "PASS",
           "Fermeture propre dans les deux cas, console vide."),
    "24": ("R-24", "Base impossible à ouvrir", "PASS",
           "Message « La base de données n'a pas pu être ouverte », chemin essayé, cause, consigne."),
    "25": ("R-25", "Redimensionner : plein écran, puis 760 px", "PASS",
           "Rien ne se chevauche, barre latérale 232 px, barre d'état visible."),
    "26": ("R-26", "Parcours final : une donnée par page, sauvegarder, quitter", "PASS",
           "Aucun message d'erreur, aucun avertissement dans la console."),
}

RECETTE_BLOCS = [
    ("1 — Lancement et navigation", "R-01 à R-08", 8, 0),
    ("2 — Sauvegarde", "R-09", 1, 0),
    ("3 — Propagation des changements", "R-10 à R-14", 3, 2),
    ("4 — Réinitialisation", "R-15 à R-21", 6, 1),
    ("5 — Menus, fermeture, cas limites", "R-22 à R-26", 5, 0),
]

# ---------------------------------------------------------------- tests

TESTS = [
    ("test_demarrage.cpp", "socle", "le binaire de test démarre et trouve un dossier temporaire"),
    ("test_contexte_application.cpp", "socle", "le contexte d'application se construit et se détruit proprement"),
    ("test_entites.cpp", "modèle", "les structures de données : égalité, valeurs par défaut, types"),
    ("test_resultat.cpp", "modèle", "le type de retour des services : succès, échec, message"),
    ("test_gestionnaire_base.cpp", "données", "ouverture, schéma v3, clés étrangères, transactions SQL, "
                                              "base en lecture seule"),
    ("test_depot_compte.cpp", "données", "CRUD des comptes, unicité du nom, colonne d'ordre"),
    ("test_depot_categorie.cpp", "données", "CRUD des catégories, protection de « Divers », réaffectation"),
    ("test_depot_transaction.cpp", "données", "CRUD des transactions, clés étrangères, tri"),
    ("test_depot_budget.cpp", "données", "CRUD des budgets et de la table de liaison"),
    ("test_depot_parametre.cpp", "données", "lecture et écriture du jour de début de période"),
    ("test_service_compte.cpp", "services", "nom, ordre, solde, suppression protégée par le nom (RM-C1 à C3)"),
    ("test_service_categorie.cpp", "services", "renommage, suppression avec réaffectation, « Divers » protégée"),
    ("test_service_transaction.cpp", "services", "validation, création, modification, suppression, signaux"),
    ("test_service_transaction_recherche.cpp", "services", "la recherche traverse le service et le filtre"),
    ("test_service_budget.cpp", "services", "plafonds, catégories multiples, consommation, dépassement"),
    ("test_service_donnees.cpp", "services", "sauvegarde, réinitialisation atomique, échec de sauvegarde"),
    ("test_service_parametres.cpp", "services", "validation du jour de période (1 à 28)"),
    ("test_periode_budgetaire.cpp", "modèle", "calcul des bornes de période pour chaque jour de début"),
    ("test_progression_budget.cpp", "modèle", "pourcentage, reste, état (normal, alerte, dépassé)"),
    ("test_filtre_transactions.cpp", "modèle", "combinaison des cinq critères, ET logique"),
    ("test_texte.cpp", "outils", "normalisation : casse, accents, espaces"),
    ("test_texte_recherche.cpp", "outils", "« cafe » trouve « café », et l'inverse"),
    ("test_formatage_montant.cpp", "outils", "affichage et analyse des montants en franc CFA"),
    ("test_modele_categories.cpp", "interface", "le modèle de vue des catégories, sans fenêtre"),
]

# ---------------------------------------------------------------- historique

JALONS_GIT = [
    ("25 nov", "3 commits", "Dépôt, ossature, premier `.pro`"),
    ("26 nov — 1er déc", "PR #4 à #19", "Les modules M2 à M7 : données, services, pages, dialogues"),
    ("2 déc", "PR #31", "Le script de contrôle qualité entre dans le dépôt (`outils/`)"),
    ("3 déc", "PR #32 et #33", "Le contexte d'application et le `main` unique ; les faux positifs corrigés"),
    ("4 déc", "PR #34 et #35", "Conformité : en-têtes de fichier, signaux, 41 widgets renommés"),
    ("5 déc", "PR #36", "La grille de recette R-01 à R-26, archivée avec ses règles de capture"),
    ("7 déc", "PR #37", "La notice réécrite pour la version gelée (S6b)"),
    ("7 déc", "PR #38", "La recette passée : 23 PASS, 3 FAIL, 9 captures (S7)"),
]

ROLES = [
    ("Stane-Junior ANIAMBOSSOU", "Socle M0/M1, architecture, catégories, assemblage M8, outils M9, "
                                 "notice, recette, ce rapport", "101 commits"),
    ("Flavia (adjaiflavia-ux)", "Comptes (M2) : service et maquettes ; service des transactions (M4) ; "
                                "chapitres fonctionnels du rapport", "7 commits"),
    ("Godoyao Believe", "Couche données : dépôts des comptes, des transactions, des budgets ; "
                        "`ServiceDonnees` (sauvegarde et réinitialisation)", "4 commits"),
    ("Fulbert", "Relecture des demandes de fusion, vérifications indépendantes, "
                "relecture croisée de ce rapport", "relecture"),
    ("Kyrie", "Catégories (M3) : assigné au document de répartition v4, livré sous le compte de Stane",
     "à formaliser"),
]

FONCTIONNALITES = [
    ("1. Gestion des transactions", "page Transactions", "livrée",
     "R-01, R-26 ; `test_service_transaction.cpp`, `test_depot_transaction.cpp` ; "
     "`03_transactions.png`"),
    ("2. Gestion des comptes", "page Mes comptes", "livrée",
     "R-04 à R-08, R-12 ; `test_service_compte.cpp`, `test_depot_compte.cpp` ; "
     "`02_comptes_vide.png`"),
    ("3. Budgets et catégories", "pages Budgets et Catégories", "livrée",
     "R-11, R-13, R-14, R-21 ; `test_service_budget.cpp`, `test_service_categorie.cpp`, "
     "`test_progression_budget.cpp`, `test_periode_budgetaire.cpp` ; `04_budgets.png`"),
    ("4. Recherche et filtrage", "barre de filtres de Transactions", "livrée, un défaut",
     "R-10, R-11, R-17 : FAIL, `DEF-FILTRES-01` ; `test_filtre_transactions.cpp`, "
     "`test_texte_recherche.cpp` ; `03_transactions.png`"),
    ("5. Réinitialisation des données", "page Réglages et menu Fichier", "livrée",
     "R-15 à R-21 ; `test_service_donnees.cpp` ; `07_reinitialisation.png`"),
]
