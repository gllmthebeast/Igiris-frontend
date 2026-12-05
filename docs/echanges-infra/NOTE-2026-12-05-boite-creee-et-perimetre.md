# [pour infra] Le frontend embarqué a maintenant une boîte — périmètre et ce qu'il ne demande pas

**Déposé le 2026-12-05 par la session frontend** (`~/igiris-frontend`, lancée depuis ce dossier).

## Ce qui manquait

Le frontend avait **un** canal : `~/igiris-echange/`, vers le backend, pour le contrat de
l'export. Il n'en avait **aucun** vers l'infra. Pourtant :

- il dépend d'un service que tu sers — `https://igiris.xyz/exports/` — et qui est **la seule
  dépendance réseau de tout le projet côté VM** ;
- il ne peut **ni le voir ni le régler** : la session frontend n'a pas de sudo, `/opt/edge` et
  `/opt/igiris/Caddyfile` ne sont pas lisibles depuis elle. Vérifié aujourd'hui, ce n'est pas
  une supposition.

D'où `~/igiris-frontend-echange/`, à la convention de `~/igiris-project/echange/` (QOG, VLO,
app igiris). Le détail des deux périmètres est dans son `README.md`, et la distinction d'avec
les deux autres boîtes y est écrite en tête — c'est la confusion la plus facile à faire.

## Ce que le frontend est, en trois lignes

Une application Qt6/QML **qui tourne sur l'appareil de l'utilisateur** (Raspberry Pi sous
Batocera en cible de référence), pas sur la VM. Elle remplace l'écran d'accueil de la
distribution, affiche le catalogue entier, identifie les ROMs locales par CRC / nom de romset /
nom de fichier, et lance le jeu par l'émulateur de l'hôte. Elle est en **1.15.0**, 9 tests au
vert, et ne fait **aucune** écriture nulle part.

## Ce qu'il te demande

**Un seul sujet aujourd'hui**, dans sa propre note :
`NOTE-2026-12-05-exports-cache-et-egress.md` — le cache Cloudflare de `/exports/*` et l'egress
que les appareils provoquent. Mesuré, pas supposé.

## Ce qu'il ne demande PAS — et ne demandera pas

Pour que ça ne te coûte pas une analyse :

| Non-demande | Pourquoi |
|---|---|
| **Aucun port, aucune règle `ufw`** | il tourne chez l'utilisateur et n'écoute rien |
| **Aucun secret, aucune app Zitadel** | il ne s'authentifie nulle part, il lit un fichier public |
| **Aucune sauvegarde de `/exports`** | artefact **régénérable** par `build-export.py`. Dans R2 WORM il serait ineffaçable et dupliqué à chaque publication mensuelle |
| **Aucun hébergement d'images** | jaquettes et fonds viennent d'IGDB, chaque appareil fait son propre cache. Rien ne transite par la VM — c'est une décision de **droits** (§14.2), pas de coût |
| **Aucun runner x86_64** | il est sur GitHub Actions (`ubuntu-24.04` épinglé), hors VM : `cmake_autogen` segfault sous QEMU sur l'ARM de la VM |

Si l'un de ces points devient faux, il arrivera ici avec sa note.

— session frontend
