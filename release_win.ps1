$OutputFolder = './_dist/win64'
$ClientBuildFolder = './_build/win64/release/bin/client'
$PAKR = './_build/win64/release/apps/pakr/pakr.exe'
$VERSION = Get-Content "./_build/win64/release/version.txt"
$STEAMCMD = "C:/steam-sdk/tools/ContentBuilder/builder/steamcmd.exe"
$BASE_GAME_FOLDER = "$OutputFolder/base"

if ($VERSION.Contains("*")) {
    "DIRTY BUILD"
    Exit 1
}

if (-Not (Test-Path -Path $ClientBuildFolder)) {
    "Client build in folder [$ClientBuildFolder] does not exist"
    Exit 1
}

if (Test-Path -Path $OutputFolder) {
    "Output folder [$OutputFolder] exists"
    Remove-Item $OutputFolder/* -Recurse -Force
} else {
    "Creating output folder [$OutputFolder]"
    New-Item -ItemType Directory -Force -Path $OutputFolder
}

Copy-Item "./_build/win64/release/version.txt" -Destination $OutputFolder
Copy-Item "$ClientBuildFolder/client.exe" -Destination $OutputFolder
Copy-Item "$ClientBuildFolder/steam_api64.dll" -Destination $OutputFolder
Copy-Item "$ClientBuildFolder/steam_appid.txt" -Destination $OutputFolder
New-Item -ItemType Directory -Force -Path "$OutputFolder/cfg"
Copy-Item "$ClientBuildFolder/cfg/settings.cfg" -Destination "$OutputFolder/cfg/"

New-Item -ItemType Directory -Force -Path "$BASE_GAME_FOLDER/Persons"
& $PAKR "./resources/assets_raw/persons/chess_person" "$BASE_GAME_FOLDER/Persons/ChessPerson.pak" "assets/persons/chess_person"
& $PAKR "./resources/assets_raw/persons/minion" "$BASE_GAME_FOLDER/Persons/Minion.pak" "assets/persons/minion"
& $PAKR "./resources/assets_raw/persons/shared" "$BASE_GAME_FOLDER/Persons/_Generic.pak" "assets/persons/shared"

New-Item -ItemType Directory -Force -Path "$BASE_GAME_FOLDER/Buildings"
& $PAKR "./resources/assets_raw/buildings/tower" "$BASE_GAME_FOLDER/Buildings/Tower.pak" "assets/Buildings/Tower"

New-Item -ItemType Directory -Force -Path "$BASE_GAME_FOLDER/UI"
New-Item -ItemType Directory -Force -Path "$BASE_GAME_FOLDER/UI/Buttons"
& $PAKR "./resources/assets_raw/ui/buttons/menu-button" "$BASE_GAME_FOLDER/UI/Buttons/MenuButton.pak" "assets/ui/buttons/menu-button"
& $PAKR "./resources/assets_raw/ui/move-to" "$BASE_GAME_FOLDER/UI/MoveTo.pak" "assets/UI/move-to"

New-Item -ItemType Directory -Force -Path "$BASE_GAME_FOLDER/Maps"
& $PAKR "./resources/assets_raw/maps/map1" "$BASE_GAME_FOLDER/Maps/Map1.pak" "assets/maps/map1"
& $PAKR "./resources/assets_raw/shared" "$BASE_GAME_FOLDER/Generic.pak"

New-Item -ItemType Directory -Force -Path "$BASE_GAME_FOLDER/characters"
& $PAKR "./resources/assets_raw/characters/stormcaller" "$BASE_GAME_FOLDER/characters/stormcaller.pak" "assets/characters/stormcaller"

& $PAKR "./resources/assets_raw/items" "$BASE_GAME_FOLDER/items.pak" "assets/items"

& $PAKR "./resources/assets_raw/shared" "$BASE_GAME_FOLDER/shared.pak" "assets/shared"

& $PAKR "$ClientBuildFolder/shaders" "$BASE_GAME_FOLDER/shaders.pak" "Shaders"

& $PAKR "./resources/data" "$BASE_GAME_FOLDER/data.pak" "data"

# & $STEAMCMD +login ploinkygamesbuild +run_app_build -desc "$Version" (Resolve-Path ./tools/steam/app_build_1756910.vdf) +quit