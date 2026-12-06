# Binauraliser

Plug-in de binauralisation multicanal en temps réel (VST3 / AU).
Chaque canal de la piste devient une source sonore omnidirectionnelle placée autour de
l'auditeur ; le tout est rendu au casque en stéréo binaurale par convolution HRTF.
Même structure que [Cross Matrix](https://github.com/rolandcahen/CrossMatrix) (JUCE, CMake).

![Interface](docs/editor.png)

- **Hérite du nombre de canaux de la piste** : de 1 à 16 entrées (mono, stéréo, 5.1, 7.1,
  quadri, octophonie, format discret…), sortie stéréo binaurale.
- **Disposition par défaut** : les sources sont réparties automatiquement autour de
  l'auditeur dès que le nombre de canaux est connu (ou change).
- **Sources omnidirectionnelles** placées en azimut, élévation et **distance**.
- **Premières réflexions sur le sol et le plafond** (sources images), de niveau et de hauteur
  réglables indépendamment. Pas de murs, donc pas de réflexions d'ordre supérieur : un peu
  d'espace et d'extériorisation sans effet de salle.
- **HRTF par défaut : Neumann KU100** (TH Köln, fichier SOFA HRIR_FULL2DEG), embarquée.
  N'importe quel fichier **SOFA** (SimpleFreeFieldHRIR) peut la remplacer.
- Positions, gains, rotation de scène et master **automatisables** ; déplacements fluides
  (fondu enchaîné de 5 ms entre filtres, pas de clic).

## Téléchargement / compilation

Comme pour Cross Matrix, les plug-ins se compilent sur Mac (binaire universel Apple
Silicon + Intel, macOS 11 ou plus récent) :

```bash
git clone --recursive <ce dépôt>
cd Binauraliser
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 10
```

Les plug-ins sont copiés automatiquement dans `~/Library/Audio/Plug-Ins/VST3/Binauraliser.vst3`
et `~/Library/Audio/Plug-Ins/Components/Binauraliser.component`. Dans Patchwork / le DAW,
relancez un scan des plug-ins puis insérez **RolandCahen › Binauraliser**.

Les sous-modules `JUCE` (8.0.9, même version que Cross Matrix) et `libmysofa` (1.3.5)
doivent être présents (`git submodule update --init`).

Si macOS bloque des plug-ins non notarisés :

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Binauraliser.vst3 ~/Library/Audio/Plug-Ins/Components/Binauraliser.component
```

## Utilisation

### Canaux

Le plug-in prend la largeur de canaux que lui donne la piste. La sortie est en stéréo ;
si l'hôte impose une sortie de même largeur que l'entrée (certaines configurations de
Reaper ou de Patchwork), le binaural sort sur les canaux 1-2 et les autres sont muets.

### Disposition par défaut

Quand le nombre de canaux change, les sources sont réparties selon la disposition choisie
(menu **Disposition**, bouton **Appliquer** pour la réappliquer à tout moment) :

| Disposition | Exemple en 8 canaux (azimut, + = gauche) |
|---|---|
| **Cercle, paire avant** *(défaut)* : 1 avant-gauche, puis sens horaire | 1 = 22,5° · 2 = −22,5° · 3 = −67,5° · 4 = −112,5° · 5 = −157,5° · 6 = 157,5° · 7 = 112,5° · 8 = 67,5° |
| **Cercle, 1 devant** : sens horaire | 1 = 0° · 2 = −45° · 3 = −90° … 8 = 45° |
| **Paires gauche / droite** : 1 G, 2 D, 3 G, 4 D… d'avant en arrière | 1 = 22,5° · 2 = −22,5° · 3 = 67,5° · 4 = −67,5° … |
| **Format de la piste** : angles normalisés (ITU) des canaux nommés | 5.1 : L 30°, R −30°, C 0°, LFE 0°, Ls 110°, Rs −110° |

En stéréo, les deux sources sont à ±30°. Une fois la session enregistrée, les positions
sont conservées : la disposition par défaut ne s'applique qu'à un nouveau nombre de canaux.

### Vue de dessus

| Geste | Effet |
|---|---|
| Glisser une source | Change l'azimut (l'élévation est conservée) |
| Alt / Cmd + glisser | Change l'azimut et l'élévation |
| Double-clic sur une source | Remet la source sur l'horizon (0°) |
| Molette sur une source | Change sa distance |

Le centre de la vue est le zénith (+90°), le cercle vert l'horizon (0°), le bord extérieur
le nadir (−90°). L'avant est en haut, la gauche à gauche. Le halo autour de chaque source
suit son niveau d'entrée.

### Paramètres automatisables

| Paramètre | Plage | Rôle |
|---|---|---|
| **Azimut n** (1–16) | −180° … +180° | 0° = devant, +90° = gauche, −90° = droite (convention SOFA) |
| **Élévation n** | −90° … +90° | +90° = au-dessus |
| **Distance n** | 0,5 … 30 m (3 m par défaut) | Distance source / auditeur (centre de la tête) |
| **Gain n** | −60 (muet) … +12 dB | Gain de la source |
| **Sol : niveau** | −60 (coupé) … 0 dB (−6 dB par défaut) | Coefficient de réflexion du sol |
| **Sol : hauteur des oreilles** | 0,2 … 10 m (1,5 m) | Hauteur des oreilles au-dessus du sol |
| **Plafond : niveau** | −60 (coupé, défaut) … 0 dB | Coefficient de réflexion du plafond |
| **Plafond : hauteur au-dessus des oreilles** | 0,2 … 10 m (1,5 m) | Distance oreilles → plafond |
| **Sol / Plafond : absorption des aigus** | 0 … 100 % (30 %) | Passe-bas du 1er ordre sur la réflexion : 0 % = aucun, puis coupure de 20 kHz à 1 kHz (30 % ≈ 8 kHz, 60 % ≈ 3,3 kHz) |
| **Rotation scène** | −180° … +180° | Fait tourner toutes les sources ensemble |
| **Master** | −60 … +12 dB | Gain de sortie |

### Distance et réflexions

Chaque source donne jusqu'à trois trajets, chacun rendu avec la HRTF de sa propre direction :

- **son direct** : gain en 1/r, 0 dB à 3 m (+6 dB à 1,5 m, −6 dB à 6 m) ;
- **réflexion du sol** : source image symétrique par rapport au sol, arrivant d'en dessous,
  avec le retard (r′ − r) / c (c = 343 m/s), le gain 1/r′ et le coefficient du sol ;
- **réflexion du plafond** : idem par rapport au plafond, arrivant d'au-dessus.

Chaque réflexion peut être filtrée par son **absorption des aigus** (passe-bas du 1er ordre
intégré au filtre de la réflexion, sans coût supplémentaire notable) ; le son direct n'est
jamais filtré.

Exemple : source devant à 3 m, oreilles à 1,5 m du sol → réflexion du sol à 4,24 m,
3,6 ms après le direct, −3 dB (1/r) plus le niveau du sol. Le son direct n'est pas retardé
selon la distance (pas de décalage temporel entre sources) ; seuls les écarts direct /
réflexions en dépendent. Un changement de distance ou de hauteur est fondu enchaîné, sans
effet Doppler.

Niveau : une source seule placée devant à 3 m, sans réflexion, a un gain d'environ 0 dB. Sur le côté, l'oreille
proche reçoit jusqu'à +6 dB environ (effet de tête normal) ; avec beaucoup de canaux
simultanés, baissez le **Master** si la sortie sature.

### HRTF

- **KU100 (défaut)** : Neumann KU100, mesures de Benjamin Bernschütz, TH Köln
  (HRIR_FULL2DEG). Pour garder le plug-in léger, une direction sur deux est conservée
  (grille d'environ 4°, 4 050 directions) ; l'interpolation entre les 4 directions voisines
  est faite en temps réel. Écart mesuré avec la grille complète de 2° : moins de 0,9 dB
  par tiers d'octave.
- **Charger SOFA…** : n'importe quel fichier SOFA *SimpleFreeFieldHRIR* (SADIE II, CIPIC,
  ARI, HUTUBS, mesures individuelles…). Le chemin est enregistré dans la session.

## Traitement du signal

Pour chaque direction de la HRTF, à la fréquence d'échantillonnage de la session :

1. Rééchantillonnage si besoin (sinus cardinal fenêtré, Kaiser).
2. Séparation **filtre à phase minimale** (méthode du cepstre réel) + **retard interaural**
   (instant d'arrivée à −20 dB du pic, par oreille). Les filtres sont tronqués à
   256 échantillons à 48 kHz au plus.
3. Normalisation : la direction frontale a une énergie moyenne de 1 (0 dB).

En temps réel, pour chaque source et chaque oreille : interpolation des 4 directions
mesurées les plus proches (pondération inverse du carré de l'angle), retard entier lu dans
la ligne à retard, partie fractionnaire du retard intégrée au filtre (sinus cardinal fenêtré
à 16 points), convolution directe vectorisée. Quand une source bouge, l'ancien et le
nouveau couple retard/filtre sont fondus enchaînés en 5 ms.

Latence déclarée à l'hôte : 7 échantillons. Queue de réverbération déclarée : 0,3 s (réflexions). Charge : environ 40 fois plus rapide que le
temps réel pour 8 canaux à 48 kHz sur un seul cœur.

## Outils en ligne de commande

```bash
# Tests (latéralisation, ITD, disposition par défaut, 5.1, mouvement sans clic, sauvegarde)
cmake --build build --target BinauralTest && ./build/BinauralTest_artefacts/Release/BinauralTest

# Rendu hors ligne d'un fichier multicanal avec exactement le moteur du plug-in
cmake --build build --target BinauralRender
./build/BinauralRender_artefacts/Release/BinauralRender entree_8canaux.wav sortie_binaurale.wav
```

Options de `BinauralRender` :

| Option | Effet |
|---|---|
| `--layout pair\|centre\|pairs\|bus` | Disposition par défaut (voir le tableau plus haut) |
| `--az a1,a2,…` / `--el e1,e2,…` | Azimuts / élévations en degrés, canal par canal |
| `--gain g1,g2,…` | Gains par source en dB |
| `--dist d1,d2,…` | Distances en mètres |
| `--floor dB,hauteur,absorption` / `--floor off` | Réflexion du sol : niveau, hauteur des oreilles (m), absorption des aigus (%) |
| `--ceiling dB,hauteur,absorption` / `--ceiling off` | Réflexion du plafond : niveau, hauteur au-dessus des oreilles (m), absorption (%) |
| `--rotation deg` / `--master dB` | Rotation de la scène / gain de sortie |
| `--sofa fichier.sofa` | Autre HRTF que le KU100 |
| `--float` | Sortie en 32 bits flottants (sinon 24 bits, normalisé à −1 dBFS en cas de saturation) |

## Régénérer la HRTF embarquée

`Resources/KU100_THK_4deg.hrir` est produit à partir du fichier SOFA complet :

```bash
pip install numpy h5py
python3 Tools/make_default_hrtf.py HRIR_FULL2DEG.sofa Resources/KU100_THK_4deg.hrir
```

## Licences

- Code : celui du dépôt.
- [JUCE](https://juce.com) : AGPLv3 / licence commerciale JUCE.
- [libmysofa](https://github.com/hoene/libmysofa) : BSD-3-Clause.
- HRTF Neumann KU100 : Benjamin Bernschütz, TH Köln, *A Spherical Far Field HRIR/HRTF
  Compilation of the Neumann KU 100* (AIA-DAGA 2013) — **CC BY-SA 3.0**. Voir
  `Resources/LICENSE-HRTF.txt`.
