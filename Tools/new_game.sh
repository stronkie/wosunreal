#!/usr/bin/env bash
# Stronkie Soft Unreal Kit - start a NEW Unreal game from the kit (run by Claude).
#   bash Tools/new_game.sh "Game Title" ShortName /path/to/new_repo_folder
# ShortName = the C++ module / project name: letters and digits only, short (e.g. SpaceTrader3D).
# Copies: the kit plugin, tools, config, intro movie, sounds, art, scripts. Makes a fresh
# Source/<ShortName> with a game mode that starts as the kit test. Never rebuild these by hand.
set -euo pipefail
TITLE="$1"; NAME="$2"; DEST="$3"
KIT="$(cd "$(dirname "$0")/.." && pwd)"
[[ "$NAME" =~ ^[A-Za-z][A-Za-z0-9]{1,19}$ ]] || { echo "ShortName: letters/digits, max 20"; exit 1; }
mkdir -p "$DEST"
cd "$KIT"
for d in Plugins Tools Config Build Content/Movies Content/Splash Content/StronkieData/Sfx Content/StronkieData/Art Content/StronkieData/Music; do
  mkdir -p "$DEST/$d"; cp -r "$d/." "$DEST/$d/"
done
rm -rf "$DEST"/Plugins/*/Binaries "$DEST"/Plugins/*/Intermediate
cp OPEN_IN_UNREAL.bat BUILD_GAME.bat .gitignore "$DEST/"
sed "s/\"WoS2\"/\"$NAME\"/g; s/World of Stronkie 2 - Stronkie Soft/$TITLE - Stronkie Soft/" WoS2.uproject > "$DEST/$NAME.uproject"
mkdir -p "$DEST/Source/$NAME"
for f in Source/WoS2.Target.cs Source/WoS2Editor.Target.cs; do
  sed "s/WoS2/$NAME/g" "$f" > "$DEST/${f//WoS2/$NAME}"
done
for f in Source/WoS2/*; do
  b=$(basename "$f"); sed "s/WoS2/$NAME/g; s/WOS2_API/${NAME^^}_API/g; s/World of Stronkie 2/$TITLE/g" "$f" > "$DEST/Source/$NAME/${b//WoS2/$NAME}"
done
GUID=$(python3 -c "import uuid;print(uuid.uuid4().hex.upper())")
sed -i "s/^ProjectID=.*/ProjectID=$GUID/; s/^ProjectName=.*/ProjectName=$TITLE/; s/^ProjectVersion=.*/ProjectVersion=0.1/; s/^Description=.*/Description=$TITLE - a Stronkie Soft game/; s/^GameTitle=.*/GameTitle=$TITLE/; s#^PlayGameMode=.*#PlayGameMode=/Script/$NAME.${NAME}GameMode#" "$DEST/Config/DefaultGame.ini"
# game-specific art stays behind: the new game gets the kit's default loading screen = Stronkie Soft logo
rm -f "$DEST/Content/StronkieData/Art/loading_screen.jpg"
sed -i "s/^LoadingScreen=.*/LoadingScreen=stronkie_soft_logo_screen.png/" "$DEST/Config/DefaultGame.ini"
mkdir -p "$DEST/Docs"
sed "s/World of Stronkie 2/$TITLE/g" Docs/ReadMe.txt > "$DEST/Docs/ReadMe.txt"
echo "New game '$TITLE' ($NAME) in $DEST - edit Tools/printkit/game.json, Tools/music/make_music.py, Config/DefaultGame.ini medals."
