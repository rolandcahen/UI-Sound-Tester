# Testeur de sons d'interaction UI

Outil local pour tester des sons d'interaction (boutons, menus, validations...) dans leur
contexte d'usage réel, comparer des variantes, et retester immédiatement après édition
dans un DAW — sans serveur, sans installation.

## Utilisation

1. Lancez `index.html` par double-clic (dans **Chrome** ou **Edge** — l'API utilisée n'est
   pas supportée par Safari/Firefox).
2. Cliquez sur **"Choisir le dossier de sons"** et sélectionnez le dossier racine qui
   contient vos sous-dossiers de sons (voir structure attendue ci-dessous).
3. Naviguez entre les pages via le menu de gauche. Chaque slot a son propre sélecteur de
   dossier (au cas où une page combine plusieurs dossiers réels, ex: WIN/FAIL) : assignez
   un fichier son à chaque slot (bouton "Assigner"), cliquez sur un nom de fichier pour
   l'écouter en aperçu, et interagissez avec le contrôle de démonstration pour l'entendre
   en contexte.
4. Éditez un son dans votre DAW, réexportez-le **en écrasant le même nom de fichier**,
   puis cliquez sur **"Rafraîchir"** (ou changez de page puis revenez) : la nouvelle
   version est immédiatement prise en compte.
5. Au prochain lancement, le dossier racine est reconnecté automatiquement (au pire un
   clic sur "Reconnecter le dossier de sons" si le navigateur a expiré la permission).
6. Les assignations (quel fichier sur quel slot) et les choix de dossier par slot sont
   mémorisés automatiquement : ils restent actifs quand vous changez de page et reviennent,
   et même si vous fermez et rouvrez l'outil.
7. Chaque page a un commentaire sous le titre (pré-rempli à partir de la nomenclature),
   directement modifiable dans la zone de texte — sauvegardé automatiquement au fil de
   la frappe.

## Fiches de configuration (sauvegarder / charger un jeu de choix)

En haut à droite : un champ **"Nom de la fiche"** + deux boutons.

- **Enregistrer la fiche** : écrit un fichier `.json` (nom de fiche, dossier racine utilisé,
  la liste complète des assignations son/dossier par page et par slot, et les commentaires
  personnalisés par page) à l'endroit de votre choix. Utile pour figer et comparer
  plusieurs propositions (ex: une fiche par commanditaire ou par piste sonore envisagée).
- **Charger une fiche** : relit un fichier `.json` précédemment enregistré et réapplique
  toutes ses assignations et commentaires (les pages/slots qui n'existent plus dans l'outil
  sont ignorés sans erreur). Les fichiers eux-mêmes doivent toujours être présents dans le
  dossier racine actuellement sélectionné — la fiche ne contient que des noms de fichiers,
  pas les sons eux-mêmes.

## Pages actuelles (section A - Sons de feedback, d'après "Détails Sons d'interactions Août 2026.rtf")

| Page | Dossier(s) réel(s) | Template |
|---|---|---|
| Bouton (CLICK) | `CLICK` | `click-pair` |
| Menu déroulant (MENU) | `MENU` | `dropdown-menu` |
| Validation (YES / NO) | `YES-NO` | `binary-outcome` |
| Quiz (WIN / FAIL) | `WIN` + `FAIL` (un par slot) | `binary-outcome` |
| Annuler (CANCEL) | `CANCEL` | `single-trigger` |
| Attente (WAIT) | `WAIT` | `single-trigger` (boucle) |
| Appui long (HOLD) | `HOLD` + `CLICK` (un par slot) | `hold-button` |
| Alerte visiteur (PROMPT) | `PROMPT` | `single-trigger` |
| Erreur dispositif (ERROR) | `ERROR` | `single-trigger` |

La section B du document (sons d'identité/contenu : OPEN/CLOSE, NEW/END, VIRC/VIRM/VIRL)
n'est pas encore intégrée, en attente des dossiers correspondants. Les items marqués ❗️
(VOL, glisser/déposer) et "à faire plus tard" (VAR, IDLE, annonces) dans le document ne
sont pas non plus couverts.

Chaque page liste tous les fichiers audio du dossier réel qui lui est assigné (par slot,
modifiable dans l'UI via le sélecteur "Dossier :" — pas besoin d'éditer le code pour
changer quel dossier alimente quel slot). Formats reconnus :
`.wav .mp3 .ogg .aiff .aif .flac .m4a`.

## Ajouter une page / modalité d'interaction

Éditez `js/pages-config.js` et ajoutez une entrée à `window.PAGES` :

```js
{
  id: "identifiant-unique",
  title: "Titre affiché dans le menu",
  template: "single-trigger", // ou "click-pair", "dropdown-menu", "binary-outcome", "hold-button"
  soundFolder: "NomDuSousDossierParDefaut",
  slots: [
    { id: "mon-slot", label: "Libellé", trigger: "onclick", mode: "oneshot" },
    // soundFolder optionnel par slot, pour surcharger le dossier par défaut de la page
    // (utile quand une page combine plusieurs dossiers réels, cf. Quiz WIN/FAIL)
  ],
}
```

`trigger` : `onclick`, `hover`, `whileclickon` (son tant que le bouton est maintenu
enfoncé) ou `onmouseout`. `mode` : `oneshot` ou `loop`.

Si la forme d'interaction est nouvelle (aucun des 5 templates existants ne convient),
créez un nouveau fichier dans `js/templates/`, enregistrez-le via
`window.PageRenderer.registerTemplate(...)`, et chargez-le dans `index.html`.

## Adapter ce testeur à un nouveau projet

Le "projet" actif (celui qui s'ouvre directement, sans aucune étape de sélection) est
entièrement défini par 2 fichiers :

- **`js/app-config.js`** — nom de l'outil affiché dans l'en-tête et le titre de l'onglet.
- **`js/pages-config.js`** — la liste des pages/situations (voir section précédente).

Tout le reste est le "moteur", indépendant du projet, à ne pas modifier en temps normal :
`index.html`, `css/style.css`, et tous les fichiers de `js/` sauf les deux ci-dessus
(y compris `js/templates/*.js`, réutilisables tels quels tant que la forme d'interaction
existe déjà — bouton simple, menu déroulant, deux issues mutuellement exclusives, appui
long, déclencheur unique).

**Pour démarrer un nouveau projet** (nouvelle nomenclature, nouvelle collection de sons) :
dupliquez tout le dossier (nouveau dépôt Git si besoin), éditez `app-config.js` et
`pages-config.js`, pointez "Choisir le dossier de sons" vers les nouveaux dossiers de
sons. Rien d'autre à changer — l'outil actuel continue de fonctionner à l'identique
puisqu'il n'y a pas de sélecteur de projet au lancement, juste ces 2 fichiers chargés en dur.

## Pourquoi pas Figma

Figma n'a pas d'accès natif (ni via plugin) à un dossier local re-scannable après édition
externe — les sons y sont des assets uploadés un par un, à re-uploader manuellement à
chaque modification. Les plugins audio existants (Audio Clip, Figma Sound Kit, Punchcut
Audio Player) reposent sur des assets uploadés ou des URLs hébergées, aucun n'offre
d'accès au système de fichiers local. Figma reste pertinent comme support de présentation
finale figée (lien partageable) une fois les sons choisis, mais pas pour le flux itératif
écoute/édition/réécoute que couvre cet outil.

## Limitation connue

Nécessite Chrome ou Edge (File System Access API). Safari et Firefox ne sont pas
supportés.

## Installer sur un autre ordinateur

Le projet est 100% autonome (HTML/CSS/JS, aucune dépendance, aucun build) : cloner ou
télécharger le dépôt, puis ouvrir `index.html` dans Chrome ou Edge suffit.

1. `git clone https://github.com/rolandcahen/UI-Sound-Tester.git` (ou "Code > Download
   ZIP" sur la page GitHub si vous ne voulez pas installer Git).
2. **Placez le dossier ailleurs que Desktop, Documents ou Downloads.** macOS bloque
   silencieusement l'accès de Chrome aux fichiers `.js`/`.css` de l'app dans ces 3 dossiers
   protégés (le `index.html` s'ouvre mais rien ne fonctionne, sans message d'erreur clair).
   Un dossier comme `~/Applications/` ou `~/Sites/` convient. Sur Windows, cette
   restriction n'existe pas.
3. Ouvrez `index.html`, cliquez sur "Choisir le dossier de sons" et sélectionnez le
   dossier de sons **local à cet ordinateur**.

**Ce qui ne se transfère pas automatiquement d'un ordinateur à l'autre** : le dossier de
sons choisi (à resélectionner sur chaque machine), les assignations et fiches de
configuration (stockées dans le navigateur de chaque ordinateur — utilisez "Enregistrer
la fiche" / "Charger une fiche" pour transférer un jeu de choix précis d'une machine à
l'autre, à condition que les mêmes fichiers existent dans le dossier de sons local des
deux côtés).

---

## Binauraliser (plug-in VST3 / AU)

Le dossier [`Binauraliser/`](Binauraliser/README.md) contient un plug-in de binauralisation
multicanal temps réel (HRTF Neumann KU100 par défaut, fichiers SOFA), construit sur le même
modèle que Cross Matrix.
