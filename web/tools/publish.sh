#!/bin/bash
# Synchronise une collection web à partir de la version locale de l'outil, avant envoi FTP.
#
# Usage :
#   web/tools/publish.sh <dossier-collection-web>                          # copie app-config.js + pages-config.js
#   web/tools/publish.sh <dossier-collection-web> "<dossier-sons-source>"  # + synchronise les sons et régénère le manifeste
#
# <dossier-sons-source> est le dossier racine complet du projet (celui qui contient les
# sous-dossiers de section, ex: "A-SONS DE FEEDBACK", "B-SONS D'IDENTITE ET CONTENU") —
# le même dossier que celui sélectionné dans l'outil local via "Choisir le dossier de sons".
#
# Exemple :
#   web/tools/publish.sh web/feedback-sounds-2026 \
#     "/Users/rolandcahen/Library/Mobile Documents/com~apple~CloudDocs/__PROJETS_2026/UNIVERSCIENCE_2026/__SONS_Interactions/___SONS-INTERATIONS_A-AV-MM_08-26"
set -e

COLLECTION="$1"
SOURCE_SONS="$2"

if [ -z "$COLLECTION" ]; then
  echo "Usage: $0 <dossier-collection-web> [dossier-sons-source]"
  exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"

# Une collection archivée dans configs/<nom>/ garde sa propre config ; sinon on prend
# celle du projet actif (js/), c'est-à-dire celle de l'outil local.
CONFIG_DIR="$ROOT/configs/$(basename "$COLLECTION")"
[ -d "$CONFIG_DIR" ] || CONFIG_DIR="$ROOT/js"
cp "$CONFIG_DIR/app-config.js" "$COLLECTION/app-config.js"
cp "$CONFIG_DIR/pages-config.js" "$COLLECTION/pages-config.js"
echo "✓ Config copiée depuis ${CONFIG_DIR#$ROOT/} (app-config.js, pages-config.js)"

# Synchronise récursivement chaque dossier "feuille" (sans sous-dossier, ex: CLICK/,
# OPEN/...) trouvé sous $1, vers le chemin qualifié correspondant dans $COLLECTION/sons/,
# en préservant les niveaux intermédiaires (ex: "A-SONS DE FEEDBACK/CLICK"). --delete ne
# s'applique qu'à chaque dossier feuille individuellement, jamais à ses voisins — un appel
# avec cette source complète ne peut donc pas effacer une section par erreur.
sync_leaf_folders() {
  local src_dir="$1"
  local rel_prefix="$2"
  local has_subdir=false
  local entry name child_rel

  for entry in "$src_dir"*/; do
    [ -d "$entry" ] || continue
    has_subdir=true
    name="$(basename "$entry")"
    if [ -n "$rel_prefix" ]; then child_rel="$rel_prefix/$name"; else child_rel="$name"; fi
    sync_leaf_folders "$entry" "$child_rel"
  done

  if [ "$has_subdir" = false ] && [ -n "$rel_prefix" ]; then
    mkdir -p "$COLLECTION/sons/$rel_prefix"
    rsync -a --delete --exclude='.DS_Store' "$src_dir" "$COLLECTION/sons/$rel_prefix/"
  fi
}

if [ -n "$SOURCE_SONS" ]; then
  mkdir -p "$COLLECTION/sons"
  sync_leaf_folders "$SOURCE_SONS/" ""
  node "$SCRIPT_DIR/build-manifest.js" "$COLLECTION"
  echo "✓ Sons synchronisés et manifeste régénéré"
fi

echo ""
echo "Reste à faire : envoyer via FTP les fichiers modifiés dans $COLLECTION"
echo "(app-config.js, pages-config.js, et si les sons ont changé : sons/ + manifest.json)"
