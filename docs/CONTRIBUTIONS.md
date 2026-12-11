# Contributions et attribution

Ce document distingue les rôles décrits dans les pièces du projet, les identités présentes dans l’historique Git public et les limites de ce que ces sources permettent d’attribuer. Il ne transforme pas un nom de module interne en attribution individuelle.

## Répartition déclarée dans les documents du projet

Le fichier source du rapport `docs/rapport/outils/donnees.py` contient un tableau de rôles et renvoie au document de répartition du Groupe 16. Cette répartition déclarée présente notamment :

| Personne / groupe | Contribution décrite dans les sources du projet | Niveau de preuve |
|---|---|---|
| Stane-Junior ANIAMBOSSOU | Socle, architecture, catégories, assemblage de l’application, outils qualité, notice et recette. | Rôle décrit dans le contenu source du rapport; identité correspondante présente dans les auteurs Git. |
| Flavia (`adjaiflavia-ux`) | Comptes et maquettes associées, service des transactions et chapitres fonctionnels du rapport. | Rôle décrit dans le contenu source du rapport; identité correspondante présente dans les auteurs Git. |
| Godoyao Believe | Couche d’accès aux données, notamment dépôts et service de gestion des données. | Rôle décrit dans le contenu source du rapport; identité correspondante présente dans les auteurs Git. |
| Fulbert | Relecture des demandes de fusion, vérifications indépendantes et relecture croisée du rapport. | Rôle de relecture déclaré; il ne faut pas le présenter comme auteur d’un fichier sur la seule base de ce rôle. |
| Kyrie | Contribution aux catégories attribuée par le document de répartition; la source du rapport précise qu’elle a été livrée sous le compte de Stane. | Attribution déclarée, mais auteur Git individuel non distinguable pour ces lignes. |
| Équipe Ca$hfl00d / Groupe 16 | Travail collectif ou attribution collective lorsque les sources ne permettent pas d’isoler un auteur. | Attribution collective, préférable à une attribution individuelle inventée. |

Les lignes de ce tableau résument le contenu déclaré par le projet; elles ne constituent pas un audit des contributions individuelles et ne prouvent pas à elles seules qui a écrit chaque ligne du code.

## Auteurs visibles dans l’historique Git de `develop`

Le clone public analysé à la révision `8180c2d6d75794dfd93693b5fb8ca4d7a8fd7eb4` contient quatre identités d’auteur Git. Le décompte par identité de commit dans cet historique est :

| Identité Git | Commits d’auteur observés | Note |
|---|---:|---|
| Stane / Stane-Junior ANIAMBOSSOU | 221 | Les deux noms partagent la même adresse d’auteur dans les métadonnées publiques; ils sont regroupés comme une seule identité pour ce décompte. |
| adjaiflavia-ux | 7 | Identité publique associée à Flavia dans le contenu du rapport. |
| Believe | 4 | Identité publique associée à Godoyao Believe dans le contenu du rapport. |

Les comptes de commits mesurent uniquement les métadonnées Git de la branche inspectée. Ils n’évaluent ni le volume ou l’importance du travail, ni les revues, ni les contributions rédigées sous le compte d’une autre personne. Fulbert et Kyrie ne sont pas identifiés comme auteurs distincts dans cet historique; leurs rôles déclarés restent donc décrits comme tels, sans leur attribuer artificiellement des commits.

## Attribution des changements S17

Les changements S17 de documentation, scripts de contrôle et commentaires sont réalisés dans le cadre de cette préparation de livraison du Groupe 16. Les commentaires de code qui nomment un auteur sont conservés seulement lorsqu’ils constituent une attribution explicite déjà présente; ce document ne réattribue pas rétroactivement les fichiers.

Pour une remise académique, joindre le document de répartition du groupe et citer la révision livrée. Ne pas se servir des seuls en-têtes de commentaires, du nombre de commits ou des anciens numéros de modules comme preuve complète de contribution.
