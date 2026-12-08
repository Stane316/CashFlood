# -*- coding: utf-8 -*-
"""Rapport final — seconde partie : chapitres 6 à 10 et annexes."""

import donnees


def blocs(fig, cap):
    B = []

    # --------------------------------------------------------------- 6. vérification
    B.append(("saut",))
    B.append(("h1", "6. La vérification : deux instruments, deux vérités"))
    B.append(("lead",
              "Nous avons deux façons de prouver que l'application fonctionne, et elles ne prouvent "
              "pas la même chose. Les tests disent que **le calcul est juste** ; la recette dit que "
              "**le logiciel sert à quelque chose**. C'est la recette qui a trouvé le défaut, et "
              "aucun des 423 tests ne pouvait le voir."))
    B.append(("image", {"chemin": fig("fig_tests_recette.png"), "largeur_cm": 15.6,
                        "legende": "Figure 5 — ce que chaque instrument peut prouver, et le point "
                                   "où ils ne se remplacent pas."}))
    B.append(("h2", "6.1 Les 423 tests automatiques"))
    B.append(("p",
              "Les tests vivent dans `tests/tests.pro`, un exécutable unique, et ils n'ouvrent "
              "**aucune fenêtre** : ils construisent une base `:memory:` et appellent les services. "
              "24 fichiers, 6 209 lignes : les dépôts (le SQL), les services (les règles), les "
              "modèles (les calculs de période et de progression), et les outils de texte et de "
              "montants. Un fichier particulier, `registre_tests.h`, enregistre chaque classe de test "
              "dans un seul `main()` — sans lui, deux fichiers de test donneraient deux `main` et le "
              "projet ne se lierait pas."))
    B.append(("p",
              "Le résultat, sur une reconstruction complète de `develop` : **423 cas, 0 échec**, code "
              "de sortie 0. C'est ce que la notice demande de vérifier au correcteur, et c'est ce que "
              "la recette coche à sa préparation. Le détail des fichiers est en annexe C."))
    B.append(("h3", "Ce qu'un test ne peut pas voir"))
    B.append(("puces", [
        "**Il ne voit pas une page.** Il n'y a pas de barre de filtres dans son monde : c'est "
        "exactement pour cela que `DEF-FILTRES-01` a survécu à 423 cas.",
        "**Il ne juge pas une forme.** Un tableau trop large, un bouton mal placé, une couleur "
        "illisible : aucun `QCOMPARE` ne le dira.",
        "**Il ne fait pas le parcours.** Créer, quitter, relancer, retrouver ses données : c'est une "
        "histoire, pas une assertion — c'est le travail de la recette.",
    ]))
    B.append(("h2", "6.2 La recette R-01 à R-26"))
    B.append(("p",
              "La grille de recette a été écrite **avant** le passage (lot S3) : 26 lignes, cinq blocs, "
              "un geste par ligne et un critère observable. Elle a été jouée sur une **base neuve**, "
              "le 07/12/2026, sur la version `93603a9` : la grille est signée, datée, et les neuf "
              "captures sont archivées avec elle."))
    B.append(("encadre", {
        "titre": "Les cinq règles du passage",
        "lignes": [
            "**Base neuve** : le fichier `cashflood.db` est supprimé avant de commencer — sinon on "
            "récette un état qu'on ne saurait pas décrire.",
            "**L'ordre de la fiche** : les cinq blocs se suivent, et deux lignes ont une préparation "
            "explicite (R-17 se prépare avant R-16, R-24 se remet en état après).",
            "**Une ligne, un verdict** : PASS ou FAIL, jamais « à peu près » — et la valeur observée "
            "est écrite à côté du verdict.",
            "**On ne corrige pas pendant la recette** : un FAIL devient une entrée de registre avec sa "
            "gravité. Corriger à chaud, c'est recetter un code que personne n'a relu.",
            "**L'instrument est archivé** : `docs/recette/PILOTE/pilote.cpp` et sa sortie brute, pour "
            "que chaque verdict soit reproductible.",
        ],
    }))
    B.append(("table", {
        "cols": ["Bloc", "Lignes", "PASS", "FAIL"],
        "rows": [[b[0], b[1], str(b[2]), str(b[3])] for b in donnees.RECETTE_BLOCS] +
                [["**Total**", "**26**", "**23**", "**3**"]],
        "largeurs": [3.4, 1.4, 1.0, 1.0],
        "entete": "Tableau 7 — le résultat par bloc",
    }))
    B.append(("p",
              "**Les trois FAIL sont un seul défaut**, et non trois problèmes indépendants : R-10 "
              "(le filtre des comptes garde l'ancien nom après un renommage), R-11 (idem pour les "
              "catégories), R-17 (après une réinitialisation, le filtre reste sur une catégorie). "
              "Les reconnaître comme un seul défaut change la conclusion : ce n'est pas « trois "
              "choses cassées », c'est **une fonction qui ne se met pas à jour**."))
    B.append(("image", {"chemin": cap("07_reinitialisation.png"), "largeur_cm": 11.4,
                        "legende": "Capture 7 — le dialogue de réinitialisation : le résumé de ce qui "
                                   "va être effacé, la case de sauvegarde, la destination, le mot "
                                   "EFFACER. C'est la capture que la fiche cite nommément (R-16)."}))
    B.append(("h2", "6.3 Le défaut trouvé : DEF-FILTRES-01"))
    B.append(("p",
              "**Ce qu'on voit.** La barre de filtres de la page Transactions affiche les comptes et "
              "les catégories tels qu'ils existaient **au démarrage**. Toute création, tout renommage "
              "et toute suppression postérieurs ne s'y voient qu'après une relance."))
    B.append(("code",
              "// src/ui/widgets/barre_filtres.cpp\n"
              "BarreFiltres::BarreFiltres(QWidget *parent) : QWidget(parent)\n"
              "{\n"
              "    ...\n"
              "    remplir_listes();     // ligne 47 : le seul appel de tout le depot\n"
              "}\n"
              "\n"
              "// aucun autre appel a remplir_listes() n'existe dans src/ :\n"
              "// rien ne peut donc reconstruire ces listes apres une creation ou un renommage."))
    B.append(("p",
              "**Gravité : haute.** Les filtres sont la fonction du module M4, et la page Transactions "
              "est l'écran de consultation principal. Concrètement : sur une base neuve, on crée un "
              "compte, on veut filtrer par ce compte — et il n'est pas dans la liste."))
    B.append(("p",
              "**Ce qui a été fait.** Le défaut est **entré au registre** avec sa gravité, son "
              "symptôme, la ligne de code et un correctif proposé en quatre points (rendre "
              "`remplir_listes()` publique et idempotente ; vider les listes avant de les remplir ; "
              "l'appeler depuis `PageTransactions::rafraichir()` ; ajouter un test d'interface qui "
              "vérifie qu'une catégorie créée apparaît dans le filtre). Il **n'est pas corrigé** : "
              "c'est la règle de la fiche M8, et un correctif écrit pendant une recette n'aurait été "
              "relu par personne."))
    B.append(("p",
              "Pourquoi ce défaut est instructif : il est **invisible pour les tests** (aucun test ne "
              "construit de barre de filtres), **invisible pour la compilation** (rien n'est faux), et "
              "**visible pour un utilisateur en dix secondes**. C'est la démonstration qu'une recette "
              "n'est pas un supplément d'âme : c'est un instrument différent."))
    B.append(("h2", "6.4 Ce que la vérification a changé"))
    B.append(("p",
              "Trois choses, et aucune n'est un chiffre. **Un défaut réel a été trouvé** — c'est la "
              "raison d'être d'une recette. **Les deux lignes qui font peur ont été confirmées** : "
              "R-16 (réinitialisation avec sauvegarde) et R-19 (sauvegarde en échec) sont les deux "
              "endroits où l'on pouvait perdre les données d'un utilisateur ; les deux passent, et le "
              "message d'échec dit exactement ce qu'il faut — « Rien n'a été effacé ». Enfin, **une "
              "phrase a pu être écrite sans mentir**, et c'est celle qui résume le projet :"))
    B.append(("citation",
              "La recette M8 (R-01 à R-26) a été passée sur une base neuve le 07/12/2026, sur la "
              "version `93603a9` du dépôt. Les 26 lignes ont un verdict : 23 PASS, 3 FAIL. Les trois "
              "FAIL relèvent d'un même défaut, DEF-FILTRES-01 (la barre de filtres n'est jamais "
              "rafraîchie), inscrit au registre avec une gravité haute et un correctif proposé, et "
              "non corrigé pendant la recette. Le passage présenté ici est un passage technique "
              "(Linux, Qt 5.15.15) ; le passage officiel sur Windows avec Qt 5.12.12 reste à faire."))
    B.append(("p",
              "**Les limites du passage**, écrites ici et pas en note de bas de page : la recette a été "
              "jouée sur **Linux + Xvfb avec Qt 5.15.15**, alors que le rendu est jugé sur **Windows + "
              "Qt 5.12.12**. Les comportements sont transposables (aucun chemin n'est codé en dur), "
              "**le rendu visuel ne l'est pas** : les captures ne montrent ni la police, ni les marges, "
              "ni la barre de titre de Windows. Le document de recette porte deux lignes de signature ; "
              "la première est remplie, la seconde attend le passage officiel de 1 h 30."))

    # --------------------------------------------------------------- 7. décisions
    B.append(("saut",))
    B.append(("h1", "7. Décisions et écarts assumés"))
    B.append(("lead",
              "Un projet ne se juge pas seulement sur ce qu'il fait, mais sur ce qu'il a **choisi**. "
              "Voici les huit questions que le cahier des charges laissait ouvertes, ce qu'on a "
              "décidé, et où la décision se lit dans le code."))
    B.append(("h2", "7.1 Les huit décisions ouvertes (DO-1 à DO-8)"))
    B.append(("table", {
        "cols": ["Id", "La question", "La décision", "Ce que ça change", "Où ça se voit"],
        "rows": [[d[0], d[1], d[2], d[3], d[4]] for d in donnees.DECISIONS],
        "largeurs": [0.6, 1.9, 3.3, 2.4, 2.2],
        "entete": "Tableau 8 — les décisions qui n'étaient pas dans le sujet",
        "petit": True,
    }))
    B.append(("p",
              "Deux de ces décisions méritent un mot de plus, parce qu'elles dépassent le sujet. "
              "**DO-3** (sauvegarde avant effacement) transforme une fonction dangereuse en fonction "
              "acceptable : c'est la seule ligne du cahier des charges où l'utilisateur peut tout "
              "perdre, et une erreur de clic ne doit pas être irréversible. **DO-5** (jour de début de "
              "période global) répond à un besoin réel — un salarié payé le 25 ne raisonne pas en mois "
              "calendaires — sans ajouter un réglage par budget."))
    B.append(("h2", "7.2 Les décisions produit (PQ-1 à PQ-8)"))
    B.append(("table", {
        "cols": ["Question", "Décision validée", "Conséquence"],
        "rows": [
            ["« cafe » doit-il trouver « café » ?", "oui, recherche sans accents",
             "les textes sont normalisés avant comparaison"],
            ["Catégories communes ou séparées par type ?", "une liste unique pour le MVP",
             "une seule table `categories`, sans colonne de type"],
            ["Une dépense peut-elle rendre un solde négatif ?", "oui, affiché en rouge",
             "aucune règle de blocage, la couleur **et** le texte le signalent"],
            ["Virements entre comptes ?", "hors MVP", "aucun changement du socle"],
            ["Catégories par défaut ?", "neuf, dont « Divers » protégée",
             "jeu de départ inséré au premier lancement et après réinitialisation"],
            ["Dernière catégorie d'un budget supprimée ?", "le budget est supprimé, après un message",
             "la confirmation liste les budgets concernés"],
            ["Dates futures ?", "autorisées, comptées dans les soldes", "aucun filtre sur la date"],
            ["Jour de début : global ou par budget ?", "global, un seul réglage",
             "table `parametres`, `ServiceParametres`"],
        ],
        "largeurs": [3.0, 2.6, 3.2],
        "entete": "Tableau 9 — les huit décisions produit validées à la porte G1 (22 novembre)",
        "petit": True,
    }))
    B.append(("h2", "7.3 Les huit écarts entre les documents et le produit"))
    B.append(("p",
              "Un écart n'est pas une faute : c'est une différence entre ce qu'un document prévoyait et "
              "ce que le produit fait. Nous en avons huit, tous identifiés **pendant** la recette, et "
              "tous consignés. Les deux plus importants : le **bandeau « Aucun compte »** est devenu un "
              "**état vide** (il ne s'affiche que là où il y a quelque chose à dire), et la **base "
              "inaccessible** ouvre désormais une page qui explique **au lieu de** fermer la fenêtre."))
    B.append(("table", {
        "cols": ["L'écart", "Pourquoi", "Ce qu'on en dit", "Statut"],
        "rows": [[e[0], e[1], e[2], e[3]] for e in donnees.ECARTS],
        "largeurs": [2.1, 3.0, 3.0, 1.4],
        "entete": "Tableau 10 — les huit écarts, et ce qu'on décide d'en faire",
        "petit": True,
    }))
    B.append(("encadre", {
        "titre": "La règle qu'on s'est donnée sur les écarts",
        "lignes": [
            "**On ne réécrit pas la recette pour coller au code.** Un comportement observé contraire "
            "à la fiche est un FAIL, et il se qualifie ; il ne devient pas un PASS par commodité.",
            "**On ne réécrit pas la fiche non plus.** Elle décrit un état daté du produit ; la "
            "corriger pour qu'elle ait raison effacerait la trace de ce qu'on a appris.",
            "**On ne corrige pas le code pendant une recette.** Un correctif à chaud est un correctif "
            "que personne n'a relu.",
            "Conséquence assumée : ce rapport contient **trois FAIL et huit écarts**. C'est plus "
            "honnête que zéro, et c'est plus utile.",
        ],
    }))

    # --------------------------------------------------------------- 8. difficultés
    B.append(("saut",))
    B.append(("h1", "8. Difficultés rencontrées"))
    B.append(("lead",
              "Sept choses nous ont coûté du temps. Elles sont ici parce qu'un rapport qui ne raconte "
              "que les succès n'apprend rien à celui qui lira le prochain projet."))
    B.append(("h2", "8.1 Le script du professeur : de 430 erreurs à zéro"))
    B.append(("p",
              "Le contrôle de qualité du professeur a donné, au premier passage, **430 ERREUR et 475 "
              "AVERT** sur 136 fichiers. Le réflexe aurait été de « corriger » au hasard. Nous avons "
              "plutôt classé : 81 `COM-03` (commentaires obligatoires), 286 `FMT-06` (formatage), 41 "
              "`NOM-07` (noms de widgets), 6 `OLD-02` (en-têtes), et 6 `COUCHE-02` qui accusaient à "
              "tort l'architecture."))
    B.append(("p",
              "Deux lots de conformité ont fermé **367 erreurs**, puis un troisième les dernières : "
              "**0 ERREUR**, 311 avertissements, dont **2 justifiés par écrit** — `TR-01` et `NOM-05`, "
              "tous deux faux. Les 6 `COUCHE-02` n'ont pas été justifiés : ils ont été fermés en "
              "déplaçant les dépendances, ce qui était la bonne réponse."))
    B.append(("p",
              "**Ce qu'on en retient** : un contrôle automatique ne dit pas « c'est mal », il dit « ce "
              "n'est pas la forme attendue ». La valeur du travail est de décider, cas par cas, si "
              "c'est le code ou le contrôle qui a raison — et de l'écrire."))
    B.append(("h2", "8.2 Deux fichiers de test, deux main()"))
    B.append(("p",
              "`QTEST_MAIN` écrit un `main()` par fichier. Avec deux fichiers de test dans le même "
              "projet, l'édition de liens échoue sur un « multiple definition of main » incompréhensible. "
              "La solution est un petit registre (`tests/registre_tests.h`) où chaque fichier "
              "s'enregistre, et un `main_tests.cpp` qui les lance tous."))
    B.append(("p",
              "**Ce qu'on en retient** : un harnais de test est un composant du projet, pas un détail. "
              "Le nôtre tient en 30 lignes et il explique, en commentaire, pourquoi il existe."))
    B.append(("h2", "8.3 L'ordre des comptes qui ne survivait pas au redémarrage"))
    B.append(("p",
              "Une colonne `ordre` était calculée à l'affichage (par nom, puis par identifiant) au lieu "
              "d'être stockée. Monter un compte changeait l'écran, et le redémarrage remettait tout "
              "dans l'ordre alphabétique. La correction a consisté à **persister** l'ordre et à "
              "réécrire les positions dans une transaction SQL lors d'un échange."))
    B.append(("p",
              "**Ce qu'on en retient** : une exigence qui contient le mot « persiste » (EX-C3) ne se "
              "satisfait jamais à l'affichage. C'est exactement le genre de ligne qu'un test attrape "
              "s'il ouvre une deuxième base."))
    B.append(("h2", "8.4 La période qui commençait un autre jour"))
    B.append(("p",
              "Le calcul des bornes de période était juste pour un mois démarrant le 1er, et faux pour "
              "un jour de début quelconque : le 31 janvier avec un départ au 30 produisait un 30 "
              "février. `PeriodeBudgetaire` a été isolée du reste, puis testée pour **les 28 jours de "
              "départ possibles**, y compris les mois courts et les années bissextiles."))
    B.append(("p",
              "**Ce qu'on en retient** : quand une règle a des cas limites (fin de mois, année "
              "bissextile), elle mérite sa classe et ses tests propres — pas une fonction utilitaire "
              "appelée trois fois."))
    B.append(("h2", "8.5 Réinitialiser sans jamais perdre les données"))
    B.append(("p",
              "Réinitialiser est la fonction la plus dangereuse du produit : un bouton, et tout "
              "disparaît. Trois difficultés se sont ajoutées : ne rien effacer si la sauvegarde "
              "échoue ; recréer le jeu de départ **sans** recréer les paramètres de l'utilisateur ; et "
              "supporter deux réinitialisations de suite sans erreur."))
    B.append(("p",
              "La réponse est une transaction SQL unique, une vérification de la sauvegarde **avant** "
              "toute suppression, et un ordre d'opérations écrit noir sur blanc dans le service. La "
              "recette vérifie les trois cas (R-16, R-19, R-20)."))
    B.append(("p",
              "**Ce qu'on en retient** : le message d'échec fait partie de la fonction. « Rien n'a été "
              "effacé » est la phrase la plus importante de l'application."))
    B.append(("h2", "8.6 Le filtre que personne n'avait rafraîchi"))
    B.append(("p",
              "C'est le défaut du rapport (§ 6.3). Il est arrivé par une pente banale : la barre de "
              "filtres remplit ses listes à la construction, parce que c'est le moment où les données "
              "existent. Tout le reste du projet rafraîchit ses vues à chaque changement — sauf elle, "
              "et personne ne l'a vu, parce que **personne n'avait rejoué le parcours complet** : "
              "créer un compte, puis filtrer dessus, dans la même session."))
    B.append(("p",
              "**Ce qu'on en retient** : un composant qui lit des données à la construction doit dire "
              "comment il les relit. C'est une question à poser à chaque revue, et elle tient en une "
              "phrase : « et si la donnée change après toi ? »"))
    B.append(("h2", "8.7 La barre latérale de 220 pixels"))
    B.append(("p",
              "L'interface actuelle utilise une barre de navigation sombre de 220 px à gauche. Sur un "
              "écran de 1 100 px, elle mange un cinquième de la largeur utile — assez pour que le "
              "tableau des budgets défile horizontalement (défaut M8U-5). C'est un problème de "
              "conception, pas de largeur de colonnes : le corriger par les colonnes aurait été un "
              "bricolage."))
    B.append(("p",
              "La décision est de **reprendre le design** après le gel : barre de navigation en bas "
              "(cinq entrées avec icône et libellé), zone de contenu sur toute la largeur, tableaux "
              "redessinés. Ce chantier est planifié au § 10.3, et il commence par des maquettes."))
    B.append(("p",
              "**Ce qu'on en retient** : une décision d'interface se prend sur une maquette, pas dans "
              "un `setFixedWidth`."))

    # --------------------------------------------------------------- 9. le travail
    B.append(("saut",))
    B.append(("h1", "9. Le travail de l'équipe"))
    B.append(("h2", "9.1 Qui a fait quoi"))
    B.append(("p",
              "La répartition a suivi le principe des trois étages : un module se découpe en **données**, "
              "**services**, **interface**, et deux personnes peuvent y travailler sans se rencontrer — "
              "à condition que l'interface soit écrite après le service. Le tableau ci-dessous dit ce "
              "que chacun a réellement livré, mesuré par les commits du dépôt."))
    B.append(("table", {
        "cols": ["Qui", "Ce qui a été livré", "Volume"],
        "rows": [[r[0], r[1], r[2]] for r in donnees.ROLES],
        "largeurs": [2.0, 4.6, 1.4],
        "entete": "Tableau 11 — la répartition réelle",
        "petit": True,
        "note": "Le dépôt compte quatre comptes de commit ; les 101 commits de Stane incluent les "
                "lots d'assemblage et de conformité, qui ne se partagent pas.",
    }))
    B.append(("p",
              "Une remarque d'honnêteté : le module M3 (catégories) était assigné à Kyrie dans le "
              "document de répartition v4 ; il a été livré sous le compte de Stane, et la fiche de "
              "travail correspondante reste à formaliser. Ce n'est pas un détail de forme : le sujet "
              "est évalué par classement, et **chaque membre doit pouvoir expliquer ce qu'il a fait**."))
    B.append(("h2", "9.2 Ce que chacun doit savoir défendre à l'oral"))
    B.append(("table", {
        "cols": ["Sujet", "La phrase à pouvoir dire"],
        "rows": [
            ["Le socle et l'architecture",
             "« Le code sans interface est séparé de l'interface : les règles se testent sans fenêtre, "
             "et le professeur compile sans bibliothèque à configurer. »"],
            ["Les comptes (M2)",
             "« Supprimer un compte qui a des opérations demande de taper son nom, comme sur GitHub : "
             "une suppression accidentelle est impossible, et un compte vide se supprime simplement. »"],
            ["Les catégories (M3)",
             "« Supprimer une catégorie déplace ses opérations vers Divers dans une seule opération "
             "atomique : tout réussit ou rien ne change, et aucune opération n'est perdue. »"],
            ["Les transactions (M4)",
             "« Le service valide et renvoie un message clair ; la base n'est que le dernier filet. Le "
             "tableau trie sur des valeurs, pas sur le texte affiché. »"],
            ["Les budgets (M5)",
             "« Un budget couvre plusieurs catégories et se mesure sur une période qui peut commencer "
             "le 25 du mois : c'est le besoin réel, et c'est un seul réglage global. »"],
            ["La sauvegarde et la réinitialisation (M7)",
             "« Si la sauvegarde échoue, rien n'est effacé : le message le dit, et le bouton sans "
             "sauvegarde reste une décision explicite de l'utilisateur. »"],
            ["La vérification (M8, M9)",
             "« 423 tests prouvent que le calcul est juste ; 26 lignes de recette prouvent que le "
             "logiciel sert à quelque chose. La recette a trouvé un défaut que les tests ne pouvaient "
             "pas voir. »"],
        ],
        "largeurs": [1.9, 5.9],
        "entete": "Tableau 12 — la phrase de défense de chaque module",
        "petit": True,
    }))
    B.append(("h2", "9.3 Comment on a travaillé"))
    B.append(("p",
              "Une branche par lot, un commit par étape cohérente, une demande de fusion par lot, et "
              "une relecture avant chaque fusion. Le dépôt porte **38 demandes de fusion pour 112 "
              "commits** : ce n'est pas du zèle, c'est ce qui permet de retrouver pourquoi une ligne "
              "existe. Chaque demande de fusion dit ce qu'elle change, ce qu'elle prouve et ce qu'elle "
              "ne fait pas."))
    B.append(("table", {
        "cols": ["Quand", "Quoi", "Ce que ça raconte"],
        "rows": [[j[0], j[1], j[2]] for j in donnees.JALONS_GIT],
        "largeurs": [1.3, 1.5, 5.0],
        "entete": "Tableau 13 — huit jalons dans l'historique",
        "petit": True,
    }))
    B.append(("h2", "9.4 Ce qu'on referait autrement"))
    B.append(("num", [
        "**Écrire la recette plus tôt.** Elle a été écrite au sixième jour ; jouée au onzième. Si elle "
        "avait existé dès le module M4, `DEF-FILTRES-01` aurait été trouvé trois jours plus tôt.",
        "**Un test d'interface par page, dès le début.** Pas pour remplacer la recette : pour attraper "
        "les erreurs de rafraîchissement, qui sont mécaniques et qu'un test répète sans se lasser.",
        "**Ne pas laisser le design pour la fin.** Il a été repoussé après le gel — c'était le bon "
        "ordre pour la note, mais c'est ce qui nous met en retard sur la dernière semaine.",
        "**Formaliser la fiche de chaque membre plus tôt.** Le code est réparti ; la documentation de "
        "répartition, elle, est arrivée après.",
    ]))

    # --------------------------------------------------------------- 10. bilan
    B.append(("saut",))
    B.append(("h1", "10. Bilan et suites"))
    B.append(("h2", "10.1 Où en est le projet"))
    B.append(("table", {
        "cols": ["Fonctionnalité", "Où", "État", "Preuves"],
        "rows": [[f[0], f[1], f[2], f[3]] for f in donnees.FONCTIONNALITES],
        "largeurs": [2.2, 1.8, 1.3, 3.5],
        "entete": "Tableau 14 — les cinq fonctionnalités obligatoires",
        "petit": True,
    }))
    B.append(("p",
              "Le MVP est **gelé** : 0 erreur au contrôle qualité, 0 avertissement de compilation, "
              "423 tests au vert, une recette passée et archivée. Ce qui reste ouvert est connu et "
              "daté : un défaut d'interface, un chantier de design, cinq bonus, une vidéo, et un "
              "passage de recette sous Windows."))
    B.append(("h2", "10.2 Ce qui est solide"))
    B.append(("puces", [
        "**L'architecture tient** : aucune dépendance ne remonte, les règles sont dans les services, "
        "et c'est vérifiable par une recherche de `#include`.",
        "**La base se protège** : clés étrangères, unicité, montants entiers — le code d'un module ne "
        "peut pas corrompre la donnée d'un autre.",
        "**Les cas dangereux sont couverts** : suppression d'un compte non vide, suppression d'une "
        "catégorie utilisée, réinitialisation avec sauvegarde en échec.",
        "**Le harnais de test est solide** : un exécutable, un `main`, 423 cas, et il tourne en "
        "quelques secondes.",
        "**Le dépôt raconte l'histoire** : 38 demandes de fusion, chacune avec sa raison.",
    ]))
    B.append(("h2", "10.3 Ce qui manque, et quand"))
    B.append(("table", {
        "cols": ["Chantier", "Pourquoi", "Durée", "Qui"],
        "rows": [
            ["Passage officiel de la recette (Windows, Qt 5.12.12)",
             "la seconde signature de la grille ; les captures définitives", "1 h 30", "Stane"],
            ["Correction de `DEF-FILTRES-01`",
             "un défaut de gravité haute sur la fonction du module M4", "1 h 30", "Stane"],
            ["Design I : navigation en bas, densité des écrans",
             "l'interface actuelle perd 220 px de largeur utile ; le tableau des budgets défile",
             "4 h de maquette + 8 h", "Flavia, puis Stane"],
            ["Les cinq bonus retenus (dossier 04)",
             "la distinction se joue là — mais **après** le gel", "≈ 1 j par bonus", "à répartir"],
            ["Vidéo de démonstration",
             "elle rehausse la production et montre le parcours réel", "1 h", "Flavia"],
            ["Fiches de travail par membre",
             "chaque membre doit pouvoir expliquer ce qu'il a livré", "3 h", "Stane"],
        ],
        "largeurs": [2.6, 3.6, 1.3, 1.4],
        "entete": "Tableau 15 — ce qui reste, avec une durée et un nom",
        "petit": True,
    }))
    B.append(("h2", "10.4 Les quatre jours qui restent"))
    B.append(("table", {
        "cols": ["Jour", "Ce qu'on fait", "Critère de sortie"],
        "rows": [
            ["lundi 7 décembre", "ce rapport, et la correction des filtres",
             "le rapport est remis en PDF et en Word ; R-10, R-11 et R-17 repassent au vert"],
            ["mardi 8 décembre", "les maquettes du design (Flavia) et le début de l'implémentation",
             "cinq écrans maquettés, la barre inférieure arbitrée"],
            ["mercredi 9 décembre", "l'implémentation du design et le premier bonus",
             "les cinq pages en barre inférieure ; 423 tests toujours au vert"],
            ["jeudi 10 décembre", "les bonus restants, la vidéo, le passage officiel de la recette",
             "9 captures Windows, grille signée deux fois"],
            ["vendredi 11 décembre", "la remise, par une seule personne, en une fois",
             "l'archive est envoyée ; la liste de contrôle de l'annexe G est cochée"],
        ],
        "largeurs": [1.6, 3.6, 3.6],
        "entete": "Tableau 16 — le plan des cinq derniers jours",
        "petit": True,
    }))
    B.append(("h2", "10.5 Mot de la fin"))
    B.append(("p",
              "Nous aurions pu livrer un dossier de 26 PASS. Il aurait fallu, pour cela, ne pas "
              "regarder les filtres, ou ne pas noter ce qu'on voyait. Le résultat est meilleur : une "
              "application vérifiée, un défaut nommé, un correctif chiffré, et un document qui ne "
              "ment sur aucune de ses limites."))
    B.append(("p",
              "Un produit parfait n'existe pas à ce stade d'un projet d'atelier. Un produit **connu**, "
              "si. C'est ce que ce rapport essaie d'être : la description honnête de ce qui marche, de "
              "ce qui ne marche pas, et de ce qu'on ferait ensuite."))

    # --------------------------------------------------------------- annexes
    B.append(("saut",))
    B.append(("h1", "Annexe A — les neuf captures de la recette"))
    B.append(("p",
              "Les captures 1 à 7 sont commentées dans le corps du rapport (chapitres 3 et 6). Les "
              "voici toutes, avec la ligne de recette qu'elles attestent. Les treize captures "
              "`annexe_*.png` du dossier de recette documentent les cas limites (dialogue de compte, "
              "refus sans compte, échec de sauvegarde, base indisponible, petite fenêtre) et ne sont "
              "pas reproduites ici."))
    B.append(("table", {
        "cols": ["Capture", "Ligne(s)", "Ce qu'on y lit"],
        "rows": [
            ["`01_lancement.png`", "R-01, R-02, R-03", "titre, trois menus, cinq entrées, chemin de la "
                                                       "base, 0 compte"],
            ["`02_comptes_vide.png`", "R-04, R-07", "l'état vide et son bouton"],
            ["`03_transactions.png`", "R-10", "la barre de filtres, le tableau, et le nouveau nom de "
                                              "compte **dans le tableau**"],
            ["`04_budgets.png`", "R-14", "un budget avec sa progression, période démarrée le 15"],
            ["`05_categories.png`", "R-11", "les neuf catégories, dont « Divers » protégée"],
            ["`06_reglages.png`", "R-14, R-21", "« Le mois commence le 15 », aperçu de période"],
            ["`07_reinitialisation.png`", "R-16", "le résumé de l'effacement, la sauvegarde, le mot "
                                                  "EFFACER"],
            ["`08_a_propos.png`", "R-22", "« Groupe 16 — IFRI/UAC — version 0.7 (MVP) » et la version "
                                          "de Qt"],
            ["`09_menu_fichier.png`", "R-02", "Sauvegarder (Ctrl+S), Réinitialiser, Quitter (Ctrl+Q)"],
        ],
        "largeurs": [1.9, 1.3, 4.6],
        "entete": "Tableau 17 — les neuf captures du dossier de recette",
        "petit": True,
    }))
    B.append(("image", {"chemin": cap("08_a_propos.png"), "largeur_cm": 8.4,
                        "legende": "Capture 8 — À propos : le groupe, la version et la version de Qt "
                                   "(R-22)."}))
    B.append(("image", {"chemin": cap("09_menu_fichier.png"), "largeur_cm": 6.6,
                        "legende": "Capture 9 — le menu Fichier, avec ses trois actions (R-02)."}))
    B.append(("saut",))
    B.append(("h1", "Annexe B — la grille de recette R-01 à R-26"))
    B.append(("p",
              "Le verdict et l'observation, pour les 26 lignes. La grille complète, signée et datée, "
              "avec les règles de capture et les huit écarts de la fiche, est dans "
              "`docs/recette/RECETTE_M8_R01_R26.md`."))
    cles = sorted(donnees.RECETTE.keys())
    B.append(("table", {
        "cols": ["Réf.", "Le geste", "Verdict", "Ce qu'on a observé"],
        "rows": [[donnees.RECETTE[k][0], donnees.RECETTE[k][1], donnees.RECETTE[k][2],
                  donnees.RECETTE[k][3]] for k in cles],
        "largeurs": [0.6, 2.5, 0.8, 4.0],
        "entete": "Tableau 18 — les 26 lignes de la recette M8 (07/12/2026)",
        "petit": True,
        "note": "23 PASS, 3 FAIL. Les trois FAIL (R-10, R-11, R-17) sont un seul défaut, "
                "DEF-FILTRES-01.",
    }))
    B.append(("saut",))
    B.append(("h1", "Annexe C — les 24 fichiers de test"))
    B.append(("p",
              "Un fichier par unité de code : les dépôts (le SQL), les services (les règles), les "
              "modèles (les calculs), les outils. Total : 6 209 lignes, 423 cas, 0 échec."))
    B.append(("table", {
        "cols": ["Fichier", "Couche", "Ce qu'il vérifie"],
        "rows": [[t[0], t[1], t[2]] for t in donnees.TESTS],
        "largeurs": [2.2, 0.9, 4.7],
        "entete": "Tableau 19 — les 24 fichiers de test",
        "petit": True,
    }))
    B.append(("saut",))
    B.append(("h1", "Annexe D — l'historique Git, résumé"))
    B.append(("p",
              "112 commits, 38 demandes de fusion, quatre comptes de commit, du 25 novembre au "
              "7 décembre. Les huit jalons du tableau 13 suffisent à raconter l'ordre des décisions ; "
              "voici les chiffres du dépôt."))
    B.append(("table", {
        "cols": ["Mesure", "Valeur"],
        "rows": [
            ["Commits sur `develop`", "112"],
            ["Demandes de fusion fusionnées", "38 (de #4 à #38)"],
            ["Fichiers suivis", "195"],
            ["Fichiers source (`src/`)", "97 fichiers, 11 391 lignes"],
            ["Fichiers de test (`tests/`)", "24 fichiers, 6 209 lignes"],
            ["Auteurs", "4 comptes : Stane (101), Flavia (7), Believe (4), et les fusions"],
            ["Étiquette de gel", "`mvp-gele`, posée sur la fusion de S6b (PR #37)"],
            ["Base de ce rapport", "`develop` = `13c33b5` (PR #38)"],
        ],
        "largeurs": [2.2, 5.6],
        "entete": "Tableau 20 — le dépôt en chiffres",
        "petit": True,
    }))
    B.append(("saut",))
    B.append(("h1", "Annexe E — mode d'emploi"))
    B.append(("h2", "E.1 Compiler"))
    B.append(("code",
              "# Dans Qt Creator : ouvrir Cashflood.pro, choisir le kit Qt 5.12.12 (MinGW),\n"
              "# puis Construire > Reconstruire.  Attendu : 0 erreur, 0 avertissement.\n"
              "#\n"
              "# En ligne de commande :\n"
              "qmake Cashflood.pro\n"
              "make -j4"))
    B.append(("h2", "E.2 Lancer les tests"))
    B.append(("code",
              "# Qt Creator : ouvrir tests/tests.pro, Exécuter qmake, Construire, puis Ctrl+R.\n"
              "# Attendu : 423 cas, 0 échec.\n"
              "#\n"
              "# En ligne de commande :\n"
              "cd tests && qmake tests.pro && make -j4 && ./tests"))
    B.append(("h2", "E.3 Vérifier la conformité"))
    B.append(("code",
              "python outils/controle_qualite.py\n"
              "# Attendu : 138 fichier(s) contrôle(s) : 0 ERREUR, 311 AVERT,\n"
              "#           2 constat(s) justifié(s) par qualite:ignore."))
    B.append(("h2", "E.4 Où sont les données"))
    B.append(("p",
              "La base est créée au premier lancement dans le dossier de données de l'utilisateur, "
              "calculé par `QStandardPaths` : sous Windows, "
              "`%APPDATA%\\IFRI-G16\\Cashflood\\cashflood.db` ; sous Linux, "
              "`~/.local/share/IFRI-G16/Cashflood/cashflood.db`. **Le chemin exact s'affiche dans la "
              "barre d'état** — c'est la première chose à lire quand quelque chose ne va pas."))
    B.append(("saut",))
    B.append(("h1", "Annexe F — registre des défauts"))
    B.append(("table", {
        "cols": ["Id", "Défaut", "Gravité", "État"],
        "rows": [
            ["`DEF-FILTRES-01`", "La barre de filtres de la page Transactions n'est jamais "
                                 "rechargée (`barre_filtres.cpp:47`) : création, renommage et "
                                 "suppression ne s'y voient qu'après relance.",
             "haute", "ouvert — correctif proposé, non appliqué"],
            ["M8U-5", "Le tableau des budgets défile horizontalement à 1 100 px (barre latérale de "
                      "220 px).", "moyenne", "ouvert — traité par le chantier design"],
            ["Les huit écarts de la fiche M8", "Voir le tableau 10 : ils ne sont pas des défauts du "
                                               "produit, mais des différences avec un document daté.",
             "—", "consignés, ni corrigés ni réécrits"],
        ],
        "largeurs": [1.4, 3.8, 0.8, 1.9],
        "entete": "Tableau 21 — ce qui est ouvert à la date de ce rapport",
        "petit": True,
    }))
    B.append(("p",
              "Le registre complet, avec le symptôme, la ligne de code et le correctif proposé en "
              "quatre points, est dans `docs/recette/REGISTRE_DEFAUTS.md`."))
    B.append(("saut",))
    B.append(("h1", "Annexe G — liste de contrôle de remise"))
    B.append(("table", {
        "cols": ["#", "Point de contrôle", "État"],
        "rows": [
            ["1", "Le dépôt compile depuis un dossier neuf, sur Qt 5.12.12", "☑ (à reconfirmer sous "
                                                                             "Windows)"],
            ["2", "Aucun `.pro.user`, aucun dossier de compilation, aucun fichier de base versionné", "☑"],
            ["3", "Les 423 tests passent", "☑"],
            ["4", "Le contrôle qualité donne 0 erreur", "☑"],
            ["5", "La notice `LISEZMOI.txt` permet de compiler et lancer sans aide", "☑"],
            ["6", "Les cinq fonctionnalités obligatoires sont livrées", "☑"],
            ["7", "La grille de recette est remplie, signée et datée", "☑ (2e signature en attente)"],
            ["8", "Les neuf captures sont archivées avec la grille", "☑"],
            ["9", "Le registre des défauts est à jour", "☑"],
            ["10", "Ce rapport est remis en PDF **et** en Word", "☑"],
            ["11", "La vidéo de démonstration est jointe", "☐ — à faire"],
            ["12", "La remise est faite par une seule personne, en une fois", "☐ — le 11/12"],
        ],
        "largeurs": [0.5, 5.2, 2.1],
        "entete": "Tableau 22 — la liste de contrôle du dossier 05",
        "petit": True,
    }))
    B.append(("p",
              "Sur douze points, dix sont fermés et deux sont datés. C'est l'état réel du dossier à la "
              "date de ce rapport — et c'est cet état, et pas un autre, que nous remettons."))

    return B
