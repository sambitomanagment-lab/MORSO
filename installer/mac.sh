#!/bin/bash
# Crea l'installer .pkg. Con i certificati Apple nelle variabili firma, altrimenti firma solo in locale.
set -euo pipefail
cd "$(dirname "$0")/.."
A=build/Morso_artefacts/Release; V=0.9.0; W=build/pkg; rm -rf "$W"; mkdir -p "$W" dist
for b in "$A/VST3/MORSO.vst3" "$A/AU/MORSO.component" "$A/Standalone/MORSO.app"; do
  ENT=(); [[ "$b" == *.app ]] && ENT=(--entitlements installer/app.entitlements)
  codesign --force --deep ${ENT[@]+"${ENT[@]}"} -s "${SIGN_APP:--}" ${SIGN_APP:+--options runtime --timestamp} "$b"
  codesign --verify --deep --strict "$b"
done
pack(){ # nome, file, destinazione
  mkdir -p "$W/$1"; ditto "$2" "$W/$1/$(basename "$2")"
  pkgbuild --analyze --root "$W/$1" "$W/$1.plist" >/dev/null
  # senza questo macOS potrebbe installare sopra una copia spostata altrove
  /usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$W/$1.plist" 2>/dev/null || /usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$W/$1.plist"
  pkgbuild --root "$W/$1" --component-plist "$W/$1.plist" --identifier "com.morso.visualizer.$1" --version $V --install-location "$3" "$W/$1.pkg"
}
pack vst3 "$A/VST3/MORSO.vst3" /Library/Audio/Plug-Ins/VST3
pack au "$A/AU/MORSO.component" /Library/Audio/Plug-Ins/Components
pack app "$A/Standalone/MORSO.app" /Applications
productbuild --distribution installer/distribution.xml --package-path "$W" ${SIGN_PKG:+--sign "$SIGN_PKG"} dist/MORSO-0.9.0-beta6-Mac.pkg
