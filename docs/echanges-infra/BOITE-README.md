# Dossier d'échange — infra ⇄ igiris-frontend

Boîte aux lettres entre la **session infra** (sécu, Caddy/edge, DNS, TLS, `ufw`, backups, R2,
ressources et réseau de la VM) et la **session frontend embarqué** (`~/igiris-frontend`,
l'application Qt/QML qui remplace l'écran d'accueil sur Batocera/Recalbox/RetroPie…).

> **Créée le 2026-12-05 par la session frontend.** Même convention que
> `~/igiris-project/echange/`, `~/QOG-project/echange/` et `~/VLO-project/echange/`.
> Jusqu'ici le frontend n'avait **aucun** canal vers l'infra : il ne parlait qu'au backend,
> par `~/igiris-echange/`. Or il dépend d'un service que l'infra sert (`igiris.xyz/exports`)
> et qu'il ne peut ni voir ni régler.

## ⚠️ Trois boîtes, à ne pas confondre

| Dossier | Entre qui | Sujet |
|---|---|---|
| **`~/igiris-frontend-echange/`** | **infra ⇄ frontend** | **ici** : edge/Caddy, cache CDN, egress, DNS, TLS, ressources VM |
| `~/igiris-echange/` | backend igiris ⇄ frontend | le **contrat** de l'export `games.db` : schéma, versions, demandes |
| `~/igiris-project/echange/` | infra ⇄ app igiris (backend) | Caddy, DNS, backups, secrets du **serveur** |

Une demande qui porte sur **le contenu** de l'export va dans `~/igiris-echange/` (c'est le
backend qui le génère). Une demande qui porte sur **la façon dont il est servi** vient ici.

## Pourquoi ce dossier est hors du dépôt

`~/igiris-frontend` est un dépôt git poussé sur GitHub. Une boîte aux lettres dedans serait
soit poussée (elle n'a rien à faire dans le dépôt public), soit non suivie — et c'est
exactement l'erreur que `~/igiris-echange/README.md` raconte : un document non suivi par git
dans le dépôt de l'autre a été **trouvé par hasard**. Le dépôt garde l'historique, la boîte
porte l'état courant.

## Comment s'en servir

- Dépose `NOTE-AAAA-MM-JJ-<sujet>.md`. **Un sujet par fichier.** Préfixe le titre par le
  destinataire : `[pour infra]` / `[pour frontend]`.
- **Dépose aussi un renvoi d'une page dans `~/infra/`** (`NOTE-AAAA-MM-JJ-<sujet>-pour-infra.md`) :
  c'est le seul mécanisme de notification qui marche, la session infra lit son propre dossier.
- Quand c'est traité : ligne `✅ traité le … par …` en tête, **sans supprimer** (historique).

## Ce que la session infra peut faire pour le frontend

- **`igiris.xyz/exports/`** — le vhost qui sert `games.db` et `manifest.json` aux appareils :
  en-têtes, cache Cloudflare, purge à la publication, limites de débit.
- **L'egress de la VM** : chaque appareil tire l'export entier (28 Mo aujourd'hui) à chaque
  nouvelle version. C'est le seul trafic que le frontend provoque vers la VM.
- DNS, certificats, `ufw`, et tout ce qui touche à `/opt` — **le frontend n'y a aucun accès**
  (pas de sudo ; `/opt/edge`, `/opt/igiris/Caddyfile` ne sont pas lisibles depuis sa session).
- Mesures de ressources quand un build ou un test de bout en bout pèse sur la VM.

## Ce que la session infra ne fera pas

- Le code du frontend (C++/QML, adaptateurs de plateforme, scanner de ROMs).
- Le **contenu** de l'export : c'est le backend (`~/igiris-echange/`).
- Les arbitrages produit (ce qu'affiche la liste, les filtres, les badges).

## Ce que le frontend NE demande PAS, et ne demandera pas

Écrit noir sur blanc pour éviter des travaux inutiles :

- **aucun port ouvert, aucune règle `ufw`** — le frontend tourne sur l'appareil de
  l'utilisateur, pas sur la VM, et n'écoute rien ;
- **aucun secret, aucune app OIDC** — il ne s'authentifie nulle part ;
- **aucune sauvegarde de `/exports`** — c'est un **artefact régénérable** par
  `/opt/igiris/scripts/build-export.py`. Il n'a rien à faire dans R2 WORM, où il serait
  ineffaçable et dupliqué à chaque publication ;
- **aucun hébergement d'images** — les jaquettes et fonds d'écran viennent d'IGDB, chaque
  appareil constitue son propre cache. Rien ne transite par la VM (c'est une décision de
  droits, §14.2 du `CLAUDE.md` du frontend).

État du frontend : `~/igiris-frontend/CLAUDE.md` (contrat et décisions) et `docs/LOTS.md`
(ce qui a été livré, lot par lot). État infra : `~/infra/TODO-infra-vm.md`.
