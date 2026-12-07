# -*- coding: utf-8 -*-
"""Rapport final — première partie : couverture, sommaire, chapitres 1 à 5."""
import os

import donnees       # les tables du projet (exigences, décisions, recette, tests, rôles)
import rendu        # les blocs, la typographie, pour les textes enrichis
from rendu import _titres  # non utilisé ici, mais garde l'import explicite


def blocs(fig, cap):
    """Construit la première partie du rapport. `fig(nom)` et `cap(nom)` rendent un chemin."""
    B = []

    # --------------------------------------------------------------- couverture
    B.append(("couverture", {
        "titre": "Ca$hfl00d",
        "sous_titre": "Rapport final — gestion de finances personnelles en Qt",
        "chapeau": "Cinq fonctionnalités, 423 tests, 26 lignes de recette, un défaut connu. "
                   "Ce document raconte ce qui a été construit, comment il a été vérifié, "
                   "et ce qui reste ouvert — sans arrondir.",
        "meta": [
            ("Groupe", "16 — IFRI/UAC"),
            ("Projet", "atelier de programmation Qt, 2026-2027"),
            ("Version livrée", "0.7 (MVP), étiquette `mvp-gele`"),
            ("Dépôt", donnees.PROJET["depot"] + " — " + donnees.PROJET["base"]),
            ("Document", "Dossier 05 — rapport et liste de contrôle de remise"),
            ("Date", donnees.PROJET["date"]),
            ("Rédaction", donnees.PROJET["redaction"]),
            ("Remise", donnees.PROJET["remise"]),
        ],
    }))
    B.append(("sommaire",))

    # --------------------------------------------------------------- 1. résumé
    B.append(("h1", "1. Résumé"))
    B.append(("lead",
              "Ca$hfl00d est une application de bureau qui tient un budget personnel : des comptes, "
              "des opérations rangées dans des catégories, des plafonds de dépenses suivis sur une "
              "période qui peut commencer le 15 du mois. Elle fonctionne **hors ligne**, dans une "
              "seule base SQLite, sur Qt 5.12.12."))
    B.append(("p",
              "Le projet est complet au sens du sujet : les **cinq fonctionnalités obligatoires** sont "
              "livrées et utilisables, les **423 tests automatiques** passent, et la **recette** "
              "R-01 à R-26 a été jouée sur une base neuve — **23 lignes sur 26 réussissent**. Les "
              "trois échecs ne sont pas trois problèmes : c'est **un seul défaut**, la barre de filtres "
              "de la page Transactions qui n'est jamais rechargée. Il est nommé, expliqué, chiffré, "
              "inscrit au registre, et **volontairement non corrigé** pendant la recette."))
    B.append(("chiffres", donnees.CHIFFRES))
    B.append(("h2", "1.1 Comment lire ce rapport"))
    B.append(("p",
              "Les chapitres 2 et 3 situent le projet et montrent le produit. Le chapitre 4 décrit "
              "l'architecture : ce sont les décisions qui expliquent le reste. Le chapitre 5 reprend "
              "les **28 exigences du cahier des charges** une par une, avec, pour chacune, ce qui est "
              "fait, **où c'est dans le code**, et **la preuve** — un test, une ligne de recette ou "
              "une capture. Le chapitre 6 expose les deux instruments de vérification et ce que "
              "chacun peut prouver ; c'est là que se trouve le défaut. Les chapitres 7 à 10 assument "
              "les écarts, racontent les difficultés, répartissent le travail et disent ce qui reste."))
    B.append(("p",
              "Trois principes de rédaction, tenus d'un bout à l'autre : **chaque affirmation est "
              "traçable** (un fichier, une ligne de recette, une capture) ; **un écart est consigné, "
              "pas maquillé** ; et **ce qui n'est pas fait est écrit comme tel**, avec sa date."))
    B.append(("encadre", {
        "titre": "En trente secondes",
        "lignes": [
            "**Ce qui marche** : les cinq fonctionnalités, 23 des 26 lignes de recette, "
            "0 erreur au contrôle qualité, 0 avertissement de compilation.",
            "**Ce qui ne marche pas** : les listes de filtres ne se rafraîchissent pas "
            "(`DEF-FILTRES-01`, gravité haute, correctif proposé, non appliqué).",
            "**Ce qui reste** : le passage officiel de la recette sous Windows, la reprise du design, "
            "les bonus, la vidéo — et une remise le 11 décembre.",
            "**Ce qu'on assume** : un MVP gelé et mesuré vaut mieux que cinq bonus fragiles.",
        ],
    }))

    # --------------------------------------------------------------- 2. contexte
    B.append(("saut",))
    B.append(("h1", "2. Contexte et cadrage"))
    B.append(("h2", "2.1 Le sujet"))
    B.append(("p",
              "L'atelier de programmation Qt demande une application de gestion de finances "
              "personnelles, écrite en C++ avec **Qt Widgets**, sur une base **SQLite**, compilable "
              "sur la version du professeur (**Qt 5.12.12**, kit **MinGW**) et remise dans un dépôt "
              "Git. Cinq fonctionnalités sont obligatoires : gérer des transactions, gérer des "
              "comptes, suivre des budgets par catégories, rechercher et filtrer, réinitialiser les "
              "données. S'y ajoutent six exigences transverses (compilation propre, démarrage sans "
              "fichier préexistant, aucun chemin absolu, cohérence des données, interface utilisable, "
              "code lisible)."))
    B.append(("p",
              "Le sujet précise aussi ce qui fait monter la note : le **socle** (le MVP complet qui "
              "compile et s'exécute), la **qualité** (noms, commentaires, structure), et la "
              "**distinction** (bonus bien intégrés, robustesse, **rapport exemplaire**, vidéo). "
              "C'est la raison d'être de ce document : il est lui-même un livrable noté."))
    B.append(("h2", "2.2 Les contraintes, et ce qu'on en a fait"))
    B.append(("table", {
        "cols": ["Contrainte", "Pourquoi elle est là", "Ce qu'on a fait"],
        "rows": [[c[0], c[1], c[2]] for c in donnees.CONTRAINTES],
        "largeurs": [3.2, 3.4, 3.4],
        "entete": "Tableau 1 — les huit contraintes du sujet et leur traitement",
        "petit": True,
    }))
    B.append(("h2", "2.3 L'équipe"))
    B.append(("p",
              "Cinq personnes, un dépôt, une règle : **celui qui écrit un module sait l'expliquer**, "
              "et celui qui relit n'est pas celui qui a écrit. La répartition détaillée, avec les "
              "charges et ce que chacun doit savoir défendre à l'oral, est au chapitre 9."))
    B.append(("h2", "2.4 Le calendrier"))
    B.append(("p",
              "Le projet a duré treize jours, du 25 novembre au 7 décembre, avec une remise fixée au "
              "11. Le chemin critique n'a jamais bougé : l'architecture d'abord (porte G1, le "
              "22 novembre), les modules ensuite, puis la vérification, puis le gel, puis la recette, "
              "et le rapport en dernier — parce qu'un rapport écrit sur des chiffres mouvants est un "
              "rapport faux."))
    B.append(("image", {"chemin": fig("fig_calendrier.png"), "largeur_cm": 15.6,
                        "legende": "Figure 1 — les six jalons du projet. Le gel du MVP précède la "
                                   "recette, qui précède ce rapport : aucun chiffre cité ici ne "
                                   "bougera plus."}))
    B.append(("h2", "2.5 La méthode de travail"))
    B.append(("p",
              "Le projet a suivi une chaîne de documents, dans cet ordre strict : **exigences** "
              "(dossier 01) → **architecture** (dossier 02) → **conventions** (dossier 03) → **fiches "
              "de module** (dossier 04) → **rapport** (dossier 05). Aucune ligne de code n'a été "
              "écrite avant que l'architecture soit validée. Ce n'est pas de la bureaucratie : c'est "
              "ce qui permet à cinq personnes d'écrire dans le même dépôt sans se marcher dessus."))
    B.append(("encadre", {
        "titre": "Les quatre règles qu'on s'est données",
        "lignes": [
            "**Comprendre avant d'écrire.** Un module commence par sa fiche : but, prérequis, étapes, "
            "critères de recette. Le code vient après.",
            "**Aucune régression.** Une fonctionnalité livrée ne casse plus : les 423 tests sont "
            "exécutés avant chaque demande de fusion.",
            "**Une branche par lot, un patch par lot, une revue par lot.** Le dépôt porte 38 demandes "
            "de fusion pour 112 commits : chaque fusion raconte une décision.",
            "**Un écart se consigne.** Quand le produit ne fait pas ce que le document promettait, on "
            "écrit pourquoi — on ne réécrit ni le document ni le code pour se donner raison.",
        ],
    }))

    # --------------------------------------------------------------- 3. le produit
    B.append(("saut",))
    B.append(("h1", "3. Le produit livré"))
    B.append(("h2", "3.1 L'écran d'arrivée"))
    B.append(("p",
              "Au lancement, la fenêtre s'ouvre sur la page **Mes comptes**. La barre d'état affiche "
              "le chemin de la base, la version du schéma et le nombre de comptes : c'est la première "
              "chose qu'on vérifie quand on nous signale un problème, et c'est ce que la recette lit "
              "à sa première ligne."))
    B.append(("image", {"chemin": cap("01_lancement.png"), "largeur_cm": 15.0,
                        "legende": "Capture 1 — le lancement sur une base neuve : cinq entrées, "
                                   "l'état vide, et dans la barre d'état le chemin de la base, "
                                   "le schéma v3 et « 0 compte(s) » (recette R-01 à R-03)."}))
    B.append(("h2", "3.2 Les cinq pages"))
    B.append(("table", {
        "cols": ["Page", "Ce qu'on y fait", "Ce qu'elle prouve"],
        "rows": [
            ["Mes comptes", "créer, renommer, ordonner, supprimer un compte ; lire le solde de chacun",
             "EX-C1 à EX-C5 ; solde recalculé, ordre persistant"],
            ["Transactions", "saisir une opération, la modifier, la supprimer ; chercher et filtrer",
             "EX-T1 à EX-T5 et EX-R1 à EX-R4 ; c'est la page la plus dense"],
            ["Budgets", "fixer un plafond sur une ou plusieurs catégories ; suivre la consommation",
             "EX-B2 à EX-B5 ; pourcentage, reste, dépassement en rouge"],
            ["Catégories", "créer, renommer, supprimer ; « Divers » est protégée",
             "EX-B1 ; aucune opération perdue à la suppression"],
            ["Réglages", "jour de début de période, sauvegarde de la base, réinitialisation",
             "EX-D1 à EX-D3 et DO-5 ; le réglage qui change tous les budgets"],
        ],
        "largeurs": [1.5, 3.6, 3.3],
        "entete": "Tableau 2 — les cinq pages et ce qu'elles démontrent",
    }))
    B.append(("image", {"chemin": cap("02_comptes_vide.png"), "largeur_cm": 13.6,
                        "legende": "Capture 2 — l'état vide de la page Mes comptes. Il ne dit pas "
                                   "seulement qu'il n'y a rien : il propose l'action (recette R-04)."}))
    B.append(("image", {"chemin": cap("03_transactions.png"), "largeur_cm": 15.0,
                        "legende": "Capture 3 — la page Transactions : la barre de filtres, le "
                                   "tableau, et le tableau qui affiche « Courant renommé » alors que "
                                   "le filtre, lui, affiche encore « Courant » (recette R-10, FAIL)."}))
    B.append(("image", {"chemin": cap("04_budgets.png"), "largeur_cm": 15.0,
                        "legende": "Capture 4 — les budgets avec leur progression, sur une période "
                                   "démarrée le 15 (recette R-14, décision DO-5)."}))
    B.append(("image", {"chemin": cap("05_categories.png"), "largeur_cm": 15.0,
                        "legende": "Capture 5 — les neuf catégories de départ : huit modifiables, "
                                   "« Divers » protégée (décision PQ-5, recette R-11)."}))
    B.append(("image", {"chemin": cap("06_reglages.png"), "largeur_cm": 15.0,
                        "legende": "Capture 6 — la page Réglages : « Le mois commence le 15 », "
                                   "l'aperçu de la période, la sauvegarde et la réinitialisation "
                                   "(recettes R-14 et R-21)."}))
    B.append(("h2", "3.3 Un parcours complet, en huit gestes"))
    B.append(("p",
              "Voilà ce que fait un utilisateur qui découvre l'application, et qui n'a jamais lu ni "
              "le code ni ce rapport. C'est le parcours que la recette rejoue à sa dernière ligne "
              "(R-26) :"))
    B.append(("num", [
        "Ouvrir l'application : la page Mes comptes est vide et propose de créer un compte.",
        "Créer « Courant » avec un solde initial de 10 000 F.",
        "Aller sur Transactions, saisir une dépense de 2 500 F en « Alimentation ».",
        "Constater que le solde du compte est passé à 7 500 F, sans avoir rien rafraîchi à la main.",
        "Créer un budget « Quotidien » de 60 000 F sur « Alimentation » et « Transport ».",
        "Lire la progression du budget : 2 500 F dépensés, 4 %, reste 57 500 F.",
        "Sauvegarder la base par Fichier → Sauvegarder la base…, puis quitter par Ctrl+Q.",
        "Relancer : le compte, l'opération et le budget sont là, avec le même chemin de base.",
    ]))
    B.append(("h2", "3.4 Ce que l'application fait et qu'on ne voit pas d'un coup d'œil"))
    B.append(("puces", [
        "**Elle se protège** : clés étrangères activées à chaque ouverture, montants entiers "
        "strictement positifs, noms de comptes et de catégories uniques.",
        "**Elle ne perd rien** : supprimer une catégorie réaffecte ses opérations à « Divers » dans "
        "une seule transaction ; supprimer un compte qui contient des opérations demande de taper son "
        "nom.",
        "**Elle se sauvegarde et se réinitialise** : la sauvegarde est proposée avant l'effacement, et "
        "si elle échoue, **rien n'est effacé**.",
        "**Elle explique ses erreurs** : six messages numérotés pour les saisies, une page entière "
        "pour une base inaccessible, avec le chemin essayé et la cause.",
    ]))
    B.append(("h2", "3.5 Ce que l'application ne fait pas"))
    B.append(("p",
              "Aucun bonus n'est implémenté à ce jour : `src/bonus/` est vide, et c'est une décision "
              "assumée (DO-7). Les cinq bonus retenus au dossier 04 se joueront **après** le gel, sur "
              "un socle qui ne bougera plus : c'est la seule façon qu'un bonus ne casse pas le MVP. "
              "La vidéo de démonstration suit la même règle (DO-8)."))

    # --------------------------------------------------------------- 4. architecture
    B.append(("saut",))
    B.append(("h1", "4. Architecture"))
    B.append(("lead",
              "Une seule idée gouverne tout le reste : **séparer ce qui calcule de ce qui affiche**. "
              "Les règles s'écrivent alors sans fenêtre, donc elles se testent ; l'interface ne décide "
              "de rien, donc elle ne peut pas mentir sur une donnée."))
    B.append(("h2", "4.1 Quatre couches, une seule direction"))
    B.append(("image", {"chemin": fig("fig_architecture.png"), "largeur_cm": 15.6,
                        "legende": "Figure 2 — les quatre couches et la règle de dépendance. Aucune "
                                   "flèche ne remonte : l'interface n'écrit jamais en base, et un "
                                   "service ne connaît aucune page."}))
    B.append(("p",
              "La règle est vérifiable, et elle a été vérifiée : `src/core/` ne contient **aucun** "
              "`#include` d'un fichier de `src/ui/`, et aucun fichier de `src/core/` n'utilise "
              "`qApp` ni ne construit de widget. Un service reçoit ses dépôts à la construction ; il "
              "ne va pas les chercher lui-même."))
    B.append(("table", {
        "cols": ["Couche", "Volume", "Dossier", "Classes principales", "Rôle"],
        "rows": [[c[0], c[1], c[2], c[3], c[4]] for c in donnees.COUCHES],
        "largeurs": [1.1, 1.0, 1.4, 3.0, 2.6],
        "entete": "Tableau 3 — ce que contient chaque couche",
        "petit": True,
    }))
    B.append(("h2", "4.2 Le modèle : huit objets, aucune dépendance"))
    B.append(("p",
              "`Compte`, `Categorie`, `Transaction`, `Budget`, `TypeTransaction`, `Resultat`, "
              "`PeriodeBudgetaire`, `ProgressionBudget`, plus `FiltreTransactions` : ce sont des "
              "structures, avec leurs règles locales (un montant est positif, une période a des "
              "bornes, un résultat est un succès ou un échec avec un message). Elles ne connaissent "
              "ni Qt Widgets ni SQL : c'est ce qui permet aux tests de les manipuler par milliers."))
    B.append(("p",
              "Deux choix méritent d'être signalés parce qu'ils reviennent dans chaque module. "
              "**`Resultat`** d'abord : les services ne renvoient pas un `bool`, ni une exception — ils "
              "renvoient un objet qui porte le succès, le message et, si besoin, la valeur. L'interface "
              "n'a donc jamais à deviner pourquoi une opération a échoué. **`TypeTransaction`** "
              "ensuite : un montant est toujours positif, et le type dit s'il entre ou s'il sort "
              "(décision DO-4) ; c'est ce qui empêche les additions de signes contradictoires."))
    B.append(("h2", "4.3 Les services : là où les règles vivent"))
    B.append(("p",
              "Six services portent les règles métier et les messages. `ServiceCompte` impose le nom "
              "unique et l'ordre ; `ServiceCategorie` protège « Divers » et réaffecte les opérations ; "
              "`ServiceTransaction` valide les six champs ; `ServiceBudget` gère les plafonds "
              "multi-catégories ; `ServiceDonnees` sauvegarde et réinitialise ; "
              "`ServiceParametres` valide le jour de période. **Aucune de ces règles n'est dans un "
              "dialogue** : un bouton peut être désactivé pour guider, il ne décide jamais."))
    B.append(("p",
              "C'est ce qui rend la recette honnête : quand la recette clique sur « Supprimer » et "
              "voit le message, elle voit le message du service — celui qu'un autre appelant "
              "recevrait aussi. Un message écrit dans l'interface aurait été invérifiable."))
    B.append(("h2", "4.4 Les dépôts et la base"))
    B.append(("p",
              "Six dépôts écrivent le SQL, et un seul objet ouvre la base : `GestionnaireBase`. Il crée "
              "le fichier, applique le schéma (version 3), active les clés étrangères, et expose de "
              "quoi ouvrir une transaction SQL. Aucun autre fichier du projet ne contient un "
              "`prepare()` ou un `exec()`."))
    B.append(("image", {"chemin": fig("fig_schema_bdd.png"), "largeur_cm": 15.6,
                        "legende": "Figure 3 — le schéma : six tables, quatre index, deux clés "
                                   "étrangères sur les transactions, une table de liaison pour les "
                                   "budgets multi-catégories."}))
    B.append(("table", {
        "cols": ["Table", "Colonnes", "Ce qu'elle porte"],
        "rows": [[c[0], c[1], c[2]] for c in donnees.TABLES_BDD],
        "largeurs": [1.6, 3.4, 3.4],
        "entete": "Tableau 4 — les six tables",
        "petit": True,
    }))
    B.append(("h2", "4.5 Les cinq flux, et le point de vigilance de chacun"))
    B.append(("table", {
        "cols": ["Flux", "Chemin dans le code", "Le point de vigilance"],
        "rows": [[c[0], c[1], c[2]] for c in donnees.FLUX],
        "largeurs": [2.0, 3.2, 3.2],
        "entete": "Tableau 5 — les cinq flux qui comptent",
        "petit": True,
    }))
    B.append(("h2", "4.6 Ce qu'on a explicitement refusé"))
    B.append(("puces", [
        "**Pas de singleton** pour la base : `GestionnaireBase` est construit par `main` et passé aux "
        "services. Un singleton aurait rendu les tests dépendants de l'ordre d'exécution.",
        "**Pas de `QSqlTableModel` directement branché sur les tables** : les règles auraient été dans "
        "les slots de l'interface, donc intestables, et un filtre aurait modifié la requête SQL.",
        "**Pas de logique dans les fichiers `.ui`** : les `.ui` décrivent une disposition, rien de "
        "plus ; l'application doit rester lisible sans ouvrir Qt Designer.",
        "**Pas de couleur seule** pour porter une information : un dépassement de budget est rouge "
        "**et** écrit en toutes lettres (« dépassé de 2 500 F »), pour rester lisible en noir et blanc "
        "comme pour un lecteur d'écran.",
    ]))

    # --------------------------------------------------------------- 5. exigences
    B.append(("saut",))
    B.append(("h1", "5. Les exigences, une par une"))
    B.append(("lead",
              "C'est le chapitre que le correcteur lira en premier, et c'est normal : il répond à une "
              "seule question — **chaque exigence du cahier des charges a-t-elle une preuve ?** Sur "
              "28 exigences, 27 sont satisfaites et une est partielle, pour une raison unique et "
              "nommée."))
    B.append(("p",
              "Chaque tableau se lit de la même façon : l'exigence telle que le dossier 01 l'écrit, "
              "**ce qui est fait**, **où c'est dans le code** (fichier, classe, parfois la ligne), et "
              "**la preuve** — un fichier de test avec son nombre de cas, une ligne de recette, une "
              "capture. Quand une preuve manque, c'est écrit ; il n'y en a qu'une, et elle est "
              "expliquée en § 6.4."))
    for bloc in donnees.EXIGENCES:
        B.append(("h2", "%s — %s" % (bloc["bloc"], bloc["titre"])))
        B.append(("p", bloc["intro"]))
        B.append(("table", {
            "cols": ["Exigence", "Ce qui est fait", "Où c'est dans le code", "La preuve"],
            "rows": [["**%s** — %s" % (i[0], i[1]), i[2], i[3], i[4]] for i in bloc["items"]],
            "largeurs": [1.7, 3.3, 2.3, 2.7],
            "entete": "Tableau — %s" % bloc["titre"],
            "petit": True,
        }))
    B.append(("h2", "5.7 Le tableau de synthèse : exigence, preuve, statut"))
    B.append(("p",
              "Le même contenu, réduit à l'essentiel, pour être lu d'un seul regard. La dernière "
              "colonne est celle qu'on nous contestera : elle est donc la plus prudente."))
    lignes = []
    statuts = {
        "EX-T": "satisfaite", "EX-C": "satisfaite", "EX-B": "satisfaite",
        "EX-R": "satisfaite", "EX-D": "satisfaite", "EX-Q": "satisfaite",
    }
    for bloc in donnees.EXIGENCES:
        for i in bloc["items"]:
            statut = statuts[bloc["bloc"]]
            if i[0] == "EX-R2":
                statut = "**partielle** — `DEF-FILTRES-01`"
            if i[0] == "EX-C2":
                statut = "satisfaite (voir `DEF-FILTRES-01`)"
            if i[0] == "EX-Q5":
                statut = "satisfaite, réserve sur les filtres"
            lignes.append([i[0], i[1], i[4], statut])
    B.append(("table", {
        "cols": ["Réf.", "Exigence", "Preuve citée", "Statut"],
        "rows": lignes,
        "largeurs": [0.8, 3.4, 4.0, 2.2],
        "entete": "Tableau 6 — les 28 exigences et leur statut",
        "petit": True,
        "note": "27 satisfaites, 1 partielle. La partielle est un défaut d'interface, pas un calcul "
                "faux : le filtrage fonctionne, la liste des valeurs proposées ne se met pas à jour.",
    }))
    B.append(("image", {"chemin": fig("fig_couverture.png"), "largeur_cm": 14.6,
                        "legende": "Figure 4 — la couverture par bloc. Le seul bloc incomplet est "
                                   "EX-R, pour la raison unique exposée en § 6.4."}))
    B.append(("h2", "5.8 Ce que la grille ne dit pas"))
    B.append(("p",
              "Trois choses importantes ne figurent dans aucune des 28 lignes, et nous les ajoutons "
              "ici, parce qu'elles font partie du produit : la **sauvegarde de la base** (hors "
              "exigences, mais c'est ce qui rend la réinitialisation acceptable), le **réglage du jour "
              "de période** (une décision DO-5 qui dépasse le sujet), et l'**état vide** des pages "
              "(une exigence d'utilisabilité qu'aucune ligne ne nomme mais que la recette R-04 "
              "vérifie). Un produit n'est pas seulement la somme de ses exigences."))

    return B
