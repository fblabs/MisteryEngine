#!/usr/bin/env bash
set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
QMAKE_BIN="/mnt/DATA/QT/6.11.2/gcc_64/bin/qmake"
LINUXDEPLOYQT="/home/fblabs/AppImages/linuxdeployqt.appimage"
DATE_STR=$(date +%Y-%m-%d)

STORY_ID="$1"

cd "$PROJECT_DIR"

if [ -z "$STORY_ID" ]; then
    MODE_NAME="Editor"
    TARGET_NAME="MisteryEngine_Editor"
    BUILD_DIR="$PROJECT_DIR/build_auto_editor"
    OUT_DIR="$PROJECT_DIR/releases/Editor_${DATE_STR}"
    DEPLOY_DIR="$PROJECT_DIR/deploy_editor"
    QMAKE_ARGS=""
    APP_CAT="Development;Game;"
else
    MODE_NAME="Standalone ($STORY_ID)"
    TARGET_NAME="$STORY_ID"
    BUILD_DIR="$PROJECT_DIR/build_auto_${STORY_ID}"
    OUT_DIR="$PROJECT_DIR/releases/Standalone_${STORY_ID}_${DATE_STR}"
    DEPLOY_DIR="$PROJECT_DIR/deploy_${STORY_ID}"
    QMAKE_ARGS="STANDALONE_STORY=${STORY_ID}"
    APP_CAT="Game;"

    if [ ! -f "$PROJECT_DIR/standalone_${STORY_ID}.qrc" ]; then
        echo "ERRORE: Manca standalone_${STORY_ID}.qrc! Esportalo prima dall'editor."
        exit 1
    fi
fi

echo "=== [1/3] Compilazione $MODE_NAME ==="
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
"$QMAKE_BIN" "$PROJECT_DIR/MisteryEngine.pro" -spec linux-g++ CONFIG+=release $QMAKE_ARGS
make -j$(nproc)

echo "=== [2/3] Preparazione cartella AppImage ==="
cd "$PROJECT_DIR"
rm -rf "$DEPLOY_DIR"
mkdir -p "$DEPLOY_DIR"
cp "$OUT_DIR/$TARGET_NAME" "$DEPLOY_DIR/"

cat << EOF > "$DEPLOY_DIR/${TARGET_NAME}.desktop"
[Desktop Entry]
Type=Application
Name=${TARGET_NAME}
Exec=${TARGET_NAME}
Icon=${TARGET_NAME}
Categories=${APP_CAT}
EOF

# Prende la prima PNG disponibile nella storia (o in stories/) come icona
ICON_SRC=$(find "$PROJECT_DIR/stories/${STORY_ID}" -name "*.png" 2>/dev/null | head -n 1)
if [ -z "$ICON_SRC" ]; then
    ICON_SRC=$(find "$PROJECT_DIR/stories" -name "*.png" 2>/dev/null | head -n 1)
fi
cp "$ICON_SRC" "$DEPLOY_DIR/${TARGET_NAME}.png"

echo "=== [3/3] Creazione AppImage con linuxdeployqt ==="
"$LINUXDEPLOYQT" "$DEPLOY_DIR/$TARGET_NAME" \
    -qmake="$QMAKE_BIN" \
    -unsupported-allow-new-glibc \
    -appimage

# Sposta l'AppImage finale nella cartella datata releases/
mv -f "$PROJECT_DIR"/${TARGET_NAME}*.AppImage "$OUT_DIR/"
rm -rf "$BUILD_DIR" "$DEPLOY_DIR"

echo "=== COMPLETATO! ==="
ls -lh "$OUT_DIR"/*.AppImage
