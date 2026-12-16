set -efu

fail() { printf 'PaintTM: %s\n' "$*" >&2; exit 1; }
exists() { [ -e "$1" ] || [ -L "$1" ]; }
keep() { fail "Leaving unrecognised or modified files in place: $1"; }

case ${1-} in install|uninstall) action=$1;; *) fail "Use make install or make uninstall";; esac
id=org.painttm.PaintTM
dirs=
case $(uname -s) in
  Darwin)
    os=mac
    dir=${HOME:?}/Applications
    name=PaintTM.app
    dirs='Contents Contents/MacOS Contents/Resources Contents/Frameworks Contents/_CodeSignature'
    files='Contents/Info.plist Contents/MacOS/PaintTM Contents/Resources/PaintTM.icns Contents/Frameworks/libSDL3.dylib Contents/_CodeSignature/CodeResources'
    extras=
    ;;
  MSYS*|MINGW*|CYGWIN*)
    os=win
    dir=$(cygpath -u "${LOCALAPPDATA:?}")/Programs
    link=$(cygpath -u "${APPDATA:?}")/Microsoft/Windows/Start\ Menu/Programs/PaintTM.lnk
    name=PaintTM
    files='PaintTM.exe PaintTM.ico SDL3.dll .install'
    extras=PaintTM.lnk
    ;;
  *)
    os=unix
    case ${XDG_DATA_HOME-} in /*) dir=$XDG_DATA_HOME;; *) dir=${HOME:?}/.local/share;; esac
    name=$id
    link=$dir/applications/$id.desktop
    icon=$dir/icons/hicolor/512x512/apps/$id.png
    files='paint .install'
    extras="$id.png $id.desktop"
    ;;
esac
case $dir in /|*[[:cntrl:]]*) fail "Invalid installation directory";; /*) :;; *) fail "Use an absolute installation path";; esac
app=$dir/$name
stage=$dir/.$id.install
new=$stage/$name
target() {
  case $1 in *.desktop|*.lnk) dest=$link;; *.png) dest=$icon;; *) dest=$app;; esac
}
receipt() {
  printf '%s\n' "$id 1"
  for path do cksum < "$path"; done
}
shortcut() {
  PTM_DIR=$(cygpath -w "$app") PTM_LINK=$(cygpath -w "$1") MSYS2_ARG_CONV_EXCL='*' powershell.exe -NoProfile -NonInteractive -Command '
    $ErrorActionPreference = "Stop"
    $path = Join-Path $env:PTM_DIR "PaintTM.exe"
    $lnk = (New-Object -ComObject WScript.Shell).CreateShortcut($env:PTM_LINK)
    if (Test-Path -LiteralPath $env:PTM_LINK) {
      if ($lnk.TargetPath -ne $path -or $lnk.Arguments) { exit 1 }
    } else {
      $lnk.TargetPath = $path
      $lnk.WorkingDirectory = $env:PTM_DIR
      $lnk.IconLocation = (Join-Path $env:PTM_DIR "PaintTM.ico") + ",0"
      $lnk.Description = "PaintTM"
      $lnk.Save()
    }'
}
owned() {
  [ -d "$app" ] && [ ! -L "$app" ] || return 1
  for p in $dirs; do [ -d "$app/$p" ] && [ ! -L "$app/$p" ] || return 1; done
  for p in $files; do [ -f "$app/$p" ] && [ ! -L "$app/$p" ] || return 1; done
  set -- $dirs $files
  [ "$(find "$app" -print | wc -l)" -eq "$(($#+1))" ] || return 1
  for p in $extras; do
    target "$p"
    if exists "$dest"; then [ -f "$dest" ] && [ ! -L "$dest" ] || return 1; fi
  done
  case $os in
    mac)
      [ "$(plutil -extract PaintTMInstall raw "$app/Contents/Info.plist")" = "$id" ] &&
      codesign --verify --deep --strict "$app";;
    win)
      [ "$(receipt "$app/PaintTM.exe" "$app/PaintTM.ico" "$app/SDL3.dll")" = "$(cat "$app/.install")" ] &&
      { ! exists "$link" || shortcut "$link"; };;
    unix)
      [ "$(receipt "$app/paint")" = "$(head -n 2 "$app/.install")" ] &&
      { ! exists "$icon" || [ "$(cksum < "$icon")" = "$(sed -n '3p' "$app/.install")" ]; } &&
      { ! exists "$link" || [ "$(cksum < "$link")" = "$(sed -n '4p' "$app/.install")" ]; };;
  esac
}
cleanup() {
  if [ "$moving" = yes ]; then
    for p in $name $extras; do
      target "$p"
      if [ "$action" = install ] && ! exists "$stage/$p"; then mv "$dest" "$stage/$p" || fail "Recover the previous install from $stage"; fi
      if exists "$stage/old/$p"; then mv "$stage/old/$p" "$dest" || fail "Recover the previous install from $stage"; fi
    done
  fi
  rm -rf "$stage"
}

if [ "$action" = uninstall ] && ! exists "$app"; then exit 0; fi
mkdir -p "$dir"
mkdir -m 700 "$stage" || fail "Another install may be active. Check $stage"
moving=no
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir "$stage/old"
if exists "$app"; then
  owned || keep "$app"
else
  for p in $extras; do target "$p"; if exists "$dest"; then keep "$dest"; fi; done
fi
if [ "$action" = install ]; then
  mkdir "$new"
  case $os in
    mac)
      for p in $dirs; do mkdir "$new/$p"; done
      c=$new/Contents
      bin=$c/MacOS/PaintTM
      lib=$c/Frameworks/libSDL3.dylib
      install -m 755 paint "$bin"
      "$2" "$c/Resources/PaintTM.icns"
      dep=$(otool -L "$bin" | sed -n 's/^[[:space:]]*\(.*libSDL3[.0-9]*\.dylib\) (compatibility.*/\1/p' | head -n 1)
      [ -n "$dep" ] || fail "Could not identify the SDL3 dylib"
      src=$dep
      if [ ! -f "$src" ]; then src=$(pkg-config --variable=libdir sdl3)/libSDL3.dylib; fi
      install -m 755 "$src" "$lib"
      for p in "$lib" "$bin"; do
        if codesign -d "$p" 2>/dev/null; then codesign --remove-signature "$p"; fi
      done
      install_name_tool -id '@rpath/libSDL3.dylib' "$lib"
      install_name_tool -change "$dep" '@executable_path/../Frameworks/libSDL3.dylib' "$bin"
      cat > "$c/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>PaintTM</string>
<key>CFBundleExecutable</key><string>PaintTM</string>
<key>CFBundleIdentifier</key><string>$id</string>
<key>PaintTMInstall</key><string>$id</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>0.1.0</string>
<key>CFBundleVersion</key><string>1</string>
<key>CFBundleIconFile</key><string>PaintTM.icns</string>
<key>LSApplicationCategoryType</key><string>public.app-category.graphics-design</string>
<key>NSHighResolutionCapable</key><true/>
<key>CFBundleDocumentTypes</key><array>
<dict><key>CFBundleTypeName</key><string>PaintTM project</string><key>CFBundleTypeRole</key><string>Editor</string>
<key>LSHandlerRank</key><string>Owner</string><key>LSItemContentTypes</key><array><string>$id.project</string></array></dict>
<dict><key>CFBundleTypeName</key><string>Image</string><key>CFBundleTypeRole</key><string>Editor</string>
<key>LSHandlerRank</key><string>Alternate</string><key>LSItemContentTypes</key><array><string>public.image</string><string>com.adobe.pdf</string></array></dict>
</array>
<key>UTExportedTypeDeclarations</key><array><dict>
<key>UTTypeIdentifier</key><string>$id.project</string><key>UTTypeDescription</key><string>PaintTM project</string>
<key>UTTypeConformsTo</key><array><string>public.data</string></array>
<key>UTTypeTagSpecification</key><dict><key>public.filename-extension</key><array><string>ptm</string></array>
<key>public.mime-type</key><string>application/x-painttm</string></dict></dict></array>
</dict></plist>
EOF
      codesign --force --sign - --timestamp=none "$lib"
      codesign --force --sign - --timestamp=none "$new"
      codesign --verify --deep --strict "$new"
      ;;
    win)
      mkdir -p "${link%/*}"
      dll=$(pkg-config --variable=prefix sdl3)/bin/SDL3.dll
      if [ ! -f "$dll" ]; then dll=$(command -v SDL3.dll) || fail "Could not find SDL3.dll"; fi
      install -m 755 paint.exe "$new/PaintTM.exe"
      install -m 755 "$dll" "$new/SDL3.dll"
      "$2" "$new/PaintTM.ico"
      shortcut "$stage/PaintTM.lnk"
      receipt "$new/PaintTM.exe" "$new/PaintTM.ico" "$new/SDL3.dll" > "$new/.install"
      ;;
    unix)
      mkdir -p "${link%/*}" "${icon%/*}"
      install -m 755 paint "$new/paint"
      "$2" "$stage/$id.png"
      exe=$(printf '%s\n' "$app/paint" | sed 's/[\\`"$]/\\&/g;s/\\/\\\\/g;s/%/%%/g')
      case $exe in *%*) exe="env \"$exe\"";; *) exe="\"$exe\"";; esac
      cat > "$stage/$id.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=PaintTM
GenericName=Paint and animation editor
Comment=Draw, edit images and animate
Exec=$exe %F
Icon=$id
Terminal=false
Categories=Graphics;2DGraphics;RasterGraphics;VectorGraphics;
Keywords=Draw;Paint;Sketch;Animation;Pixel art;
MimeType=image/png;image/jpeg;image/gif;image/webp;image/bmp;image/tiff;image/svg+xml;image/x-icon;image/vnd.adobe.photoshop;image/x-tga;image/x-xbitmap;application/pdf;application/x-painttm;
EOF
      receipt "$new/paint" "$stage/$id.png" "$stage/$id.desktop" > "$new/.install"
      ;;
  esac
fi
moving=yes
for p in $name $extras; do
  target "$p"
  if exists "$dest"; then mv "$dest" "$stage/old/$p"; fi
  if [ "$action" = install ]; then mv "$stage/$p" "$dest"; fi
done
moving=no
printf 'PaintTM %sed at %s\n' "$action" "$app"
