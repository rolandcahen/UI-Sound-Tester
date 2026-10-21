# Version web hébergée (protégée par mot de passe)

Variante statique de l'outil, pensée pour être déposée sur votre propre serveur web et
protégée par mot de passe (HTTP Basic Auth), plutôt que publiée sur un dépôt GitHub public.
Aucune dépendance, aucun build : mêmes fichiers HTML/CSS/JS que l'outil local, juste une
brique d'accès aux fichiers différente (`engine/js/web-folder-access.js` lit un
`manifest.json` par `fetch()` au lieu d'utiliser un sélecteur de dossier local).

## Structure

```
web/
├── .htaccess           # protection par mot de passe (à compléter, voir plus bas)
├── .htpasswd           # identifiants (généré, JAMAIS commité sur Git)
├── index.html          # page d'accueil : liens vers chaque collection
├── engine/              # moteur partagé (identique pour toutes les collections)
└── <collection>/
    ├── index.html
    ├── app-config.js    # titre affiché
    ├── pages-config.js  # liste des pages/situations (comme l'outil local)
    ├── manifest.json    # généré par tools/build-manifest.js
    └── sons/            # copie du dossier racine complet du projet (mêmes sous-dossiers
                          # de section qu'en local), jamais commitée sur Git
```

## Routine de mise à jour

**Toujours en local d'abord** : l'outil local (`~/Applications/UI-Sound-Tester/index.html`)
reste l'atelier de travail — itération rapide, pas d'aller-retour FTP. La version web n'est
qu'une "publication" de ce qui a été validé en local.

1. Ajoutez/organisez vos sons dans votre bibliothèque locale habituelle, testez dans
   l'outil local.
2. Si vous ajoutez une page/modalité, éditez `js/pages-config.js` en local et retestez.
3. Publiez vers la collection web en une commande, en pointant le **dossier racine complet
   du projet** (le même que celui choisi dans l'outil local via "Choisir le dossier de
   sons") :
   ```bash
   ./web/tools/publish.sh web/<collection> "<dossier-racine-complet-du-projet>"
   ```
   (omettez le 2e argument si seule la config a changé, pas les sons — voir
   `web/tools/publish.sh` pour le détail). Ça copie `app-config.js`/`pages-config.js`
   depuis la racine du dépôt et, si un dossier source est fourni, synchronise `sons/` en
   reproduisant l'arborescence complète (sections + sous-dossiers) puis régénère
   `manifest.json`. La synchronisation se fait dossier "feuille" par dossier "feuille"
   (ex: `A-SONS DE FEEDBACK/CLICK/`) : rien n'est jamais effacé en dehors du dossier
   feuille concerné.
4. Envoyez via FTP/SFTP ce qui a changé — utilisez la fonction **"Synchroniser"** de
   votre client FTP (Cyberduck, FileZilla...) plutôt qu'un glisser-déposer complet, pour
   ne transférer que les fichiers modifiés.

**Nouvelle forme d'interaction sans template existant** (rare : les 6 templates actuels —
déclencheur unique, plusieurs déclencheurs indépendants, menu déroulant, deux issues
mutuellement exclusives, appui long, bouton avec relâchement — couvrent la plupart des
cas) : créez et testez d'abord le nouveau
fichier dans `js/templates/` en local, puis copiez-le manuellement vers
`web/engine/js/templates/` et ajoutez sa balise `<script>` dans l'`index.html` de chaque
collection qui l'utilise. `publish.sh` ne gère que la config, pas les nouveaux fichiers
moteur.

## Activer la protection par mot de passe (Apache)

1. Ouvrez `web/.htaccess` et remplacez `AuthUserFile /CHEMIN/ABSOLU/A/COMPLETER/...`
   par le chemin **absolu** réel de `web/.htpasswd` une fois déposé sur votre serveur
   (pas une URL — un chemin disque, ex: `/home/votrecompte/www/web/.htpasswd`).
   Demandez ce chemin à votre hébergeur si vous ne le connaissez pas.
2. Déposez `.htaccess` **et** `.htpasswd` à la racine de `web/` sur le serveur (ils
   protègent aussi bien la page d'accueil que toutes les collections en dessous).
3. **Alternative plus simple si votre hébergeur le propose** : beaucoup de panneaux
   d'administration (cPanel, Plesk, l'espace client OVH/Gandi/o2switch...) ont une
   fonction "Protéger ce dossier par mot de passe" en quelques clics, qui gère
   `.htaccess`/`.htpasswd` automatiquement — dans ce cas, utilisez-la plutôt que les
   fichiers ci-dessus (supprimez alors `web/.htaccess` pour éviter tout conflit).
4. Identifiants actuellement configurés dans `.htpasswd` : identifiant `client`,
   mot de passe généré et communiqué séparément (à changer si besoin avec
   `htpasswd -bcB web/.htpasswd <identifiant> <mot-de-passe>`).

**Si votre hébergement tourne sous Nginx plutôt qu'Apache**, `.htaccess` ne fonctionne
pas : il faut une directive `auth_basic` dans la configuration du serveur, généralement
accessible uniquement via le panneau d'administration ou un ticket support de
l'hébergeur — dites-le-moi si c'est votre cas, la marche à suivre est différente.

## Pourquoi ne pas utiliser GitHub Pages ici

GitHub Pages est gratuit mais nécessite un dépôt **public**, et n'offre aucune
authentification avant de servir les fichiers — un mot de passe ajouté seulement en
JavaScript sur la page ne protège rien (le code source et les fichiers restent
directement accessibles). D'où le choix d'un serveur web personnel avec HTTP Basic
Auth, une protection appliquée par le serveur lui-même avant de renvoyer quoi que ce
soit.
