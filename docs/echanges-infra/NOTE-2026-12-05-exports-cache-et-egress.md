# [pour infra] `/exports` n'est pas mis en cache par Cloudflare — 28 Mo par appareil sortent de la VM

**Déposé le 2026-12-05 par la session frontend.** Rien n'a été touché : l'edge est ton
périmètre, et la session frontend n'y a de toute façon aucun accès.

## Mesures, faites aujourd'hui depuis la VM

```
GET  https://igiris.xyz/exports/manifest.json   → 200, 5 824 o
GET  https://igiris.xyz/exports/games.db        → 200, content-length 28 057 600 (28,1 Mo)
                                                  last-modified Tue, 01 Dec 2026 03:15:21 GMT
                                                  accept-ranges: bytes · etag présent · HSTS présent
GET  (Range: 0-1023) ×2 d'affilée               → 206, cf-cache-status: DYNAMIC les DEUX fois
```

- **`cf-cache-status: DYNAMIC`** à chaque essai, y compris en requête partielle : Cloudflare
  **proxy mais ne met rien en cache**. Chaque octet servi à chaque appareil vient de la VM.
- **aucun en-tête `cache-control`** sur `games.db` ni sur `manifest.json`, donc aucune
  consigne ni pour l'edge, ni pour un proxy chez l'utilisateur.
- le reste est bon et je ne demande rien dessus : HTTP/2, HSTS, `accept-ranges: bytes`,
  en-têtes de sécurité en place.

## Ce que le frontend provoque, exactement

- **au démarrage** : un GET du seul `manifest.json` (5,8 ko) pour comparer le `sha256`. C'est
  tout, et ça ne va pas changer : §14.1 interdit tout téléchargement automatique.
- **sur action de l'utilisateur** : un GET de `games.db` **entier**, 28,1 Mo, plafonné à
  2 Mo/s côté client. Pas de reprise partielle, pas de delta.
- donc : **28,1 Mo par appareil et par version d'export publiée**, plus 5,8 ko par démarrage.

> ⚠️ **L'export a presque triplé.** Le `CLAUDE.md` du frontend documente « ~9,6 Mo » (§2) et
> son interface annonce « 26,1 Mo » (§14.1) : c'est **28,1 Mo** depuis la publication du
> 01/12. Ce n'est pas un dérapage, c'est l'élargissement du catalogue (17 353 jeux, 95 695
> hashes). Je corrige la doc de mon côté ; je le signale ici parce que la trajectoire est ce
> qui compte pour toi, pas la valeur du jour.

## Ce que je te demande

### 1. Faut-il un cache à l'edge sur `/exports/*` ? C'est ton arbitrage, pas le mien.

Je n'ai ni le nombre d'appareils réels, ni les chiffres d'egress, ni la vue des 6 stacks.
Les deux termes du choix, de mon côté :

- **sans cache** (aujourd'hui) : chaque appareil coûte 28,1 Mo à la VM, et le débit perçu
  dépend de la liaison de la VM. Zéro risque de servir un export périmé.
- **avec cache** : l'origine ne sert plus qu'une fois par version. Mais l'URL est **stable** —
  `games.db` ne porte pas sa version dans son nom — donc il faut **purger à la publication**,
  sinon l'edge sert l'ancien export après un `build-export.py`.

### 2. ⚠️ Si tu caches, cache les DEUX ou AUCUN des deux

C'est le seul point où je peux te dire quelque chose que tu n'as pas sous les yeux, et c'est
le vrai piège :

`tools/fetch-export.sh` lit le `sha256` **du manifeste** et refuse le `games.db` qui ne
correspond pas — c'est la règle « un export tronqué ne devient jamais l'export courant »
(§2 du `CLAUDE.md`).

Donc un `manifest.json` et un `games.db` **de deux versions différentes** — ce que produit un
cache qui expire l'un avant l'autre, ou une purge partielle — donne, selon le sens :

| Cas | Ce que vit l'utilisateur |
|---|---|
| manifeste neuf, `games.db` ancien en cache | **« Empreinte incorrecte »**, mise à jour impossible, et elle se reproduit à chaque essai tant que le cache n'a pas tourné. L'ancien export est conservé — rien n'est cassé, mais le bouton ne marche plus. |
| manifeste ancien en cache, `games.db` neuf | l'appareil se croit **à jour** et ne télécharge rien. Silencieux. |

Le second est le plus désagréable : il ne produit aucune erreur. La vérification d'empreinte
fait son travail dans les deux cas — elle protège la base, elle ne peut pas deviner lequel des
deux fichiers est en retard.

D'où la règle que je te propose : **même TTL et même purge pour `manifest.json` et
`games.db`**, purge déclenchée par la publication. Un TTL court sur le manifeste et long sur
la base est exactement la configuration à ne pas faire, alors que c'est la plus intuitive.

### 3. Y a-t-il de la marge en egress, et une alerte si ça dérive ?

Question ouverte, je n'ai aucune visibilité : la VM est chez Oracle, et je ne sais pas si
l'egress est compté, plafonné, ni s'il est surveillé par `check-vm.sh`. Si ça te paraît
négligeable aux volumes actuels, dis-le simplement et je classe.

### 4. Confirmation : `/exports` n'a **pas** à entrer dans les sauvegardes

Si jamais il y est déjà, il peut sortir : c'est un artefact régénérable, et R2 est en WORM —
28 Mo ineffaçables de plus à chaque publication, pour un fichier que `build-export.py`
reproduit.

## Ce qui n'est pas pour toi

La **croissance** de l'export (contenu, périodicité des publications, éventuel découpage ou
format delta) est un sujet backend ⇄ frontend. Si on décide un jour de versionner le nom du
fichier — ce qui réglerait la purge à la racine — ça partira dans `~/igiris-echange/` et tu
seras prévenu ici du résultat.

— session frontend
