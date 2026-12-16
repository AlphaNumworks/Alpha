#!/bin/bash
##
## Build a release of alpha : theme + langs.
##
## Usage:
##    ./scripts/build-release.sh
##

set -uo pipefail
cd "$(dirname "$0")/.." || exit 1

themes=(
  "alpha_light local"
  "mu_light local"
  "epsilon_light local"
  "epsilon_dark local"
  "omega_light local"
  "omega_dark local"
  "upsilon_light local"
  "upsilon_dark https://github.com/lemoustachu/Upsilon-Themes"
  "arc_dark https://github.com/lolocomotive/Omega-Arc-Dark"
  "omega_shrek https://github.com/PierreDiab/Omega_Shrek"
  "miami_vice https://github.com/akhilvanka/Miami-Vice"
  "omega_trans https://github.com/coco33920/Omega-LGBT"
  "omega_kawaii https://github.com/Omega-Numworks-Prod/Omega-Kawaii-Theme"
  "omega_dracula https://github.com/Ratakor/Omega-Dracula-Theme"
  "omega_freenumworks https://github.com/PierreDiab/Omega-FreeNumworks"
  "catppuccin_mocha https://github.com/yannis300307/Upsilon-Catppuccin"
)
languages=(en fr nl pt it de es hu)

# Stop if all its not commit
if [ -n "$(git status --porcelain --untracked-files=no -- . ':!scripts' ':!apps/home/apps_layout.csv')" ]; then
  echo "Uncommitted changes: commit or stash them before building a release." >&2
  exit 1
fi

# ALPHA_BUILD is set by the Dockerfile
if [ -z "${ALPHA_BUILD:-}" ]; then
  docker build -t alpha-build scripts || exit 1
  tty=()
  [ -t 0 ] && [ -t 1 ] && tty=(-it)
  exec docker run --rm --init "${tty[@]}" -u "$(id -u):$(id -g)" -v "$PWD:$PWD" -w "$PWD" alpha-build scripts/build-release.sh
fi

version=$(git rev-parse HEAD | head -c 7)
out=binpacks/$version/release
logs=binpacks/$version/logs
mkdir -p "$out" "$logs"
failed=()
too_big=()

# run_make <log name> <make arguments...>
run_make() {
  local log=$logs/$1.log
  shift
  make -j"$(nproc)" "$@" >> "$log" 2>&1
}

# save <built file> <destination>: the checksum comes last, it marks the file as done
save() {
  mkdir -p "$(dirname "$2")" && cp "$1" "$2" && shasum -a 256 -b "$2" > "$2.sha256"
}

# report <name> <status>
report() {
  if [ "$2" -eq 0 ]; then
    echo "  ok      $1"
  else
    echo "  FAILED  $1"
    failed+=("$1")
  fi
}

build_n0100() { # <theme> <repo> <destination>
  local build=output/release/device/n0100 lang bin
  local args=(MODEL=n0100 THEME_NAME="$1" THEME_REPO="$2") log status
  rm -rf "$build"
  for lang in "${languages[@]}"; do
    bin=$3/n0100/firmware/epsilon.onboarding.$lang.internal.bin
    [ -f "$bin.sha256" ] && continue
    # make doesn't see language changes. i18n is generated on its own first, or
    # some files would be compiled with the previous header.
    log=$1.n0100.$lang
    rm -f "$build"/apps/i18n.* "$logs/$log.log"
    run_make "$log" "${args[@]}" EPSILON_I18N="$lang" "$build/apps/i18n.cpp" &&
      run_make "$log" "${args[@]}" EPSILON_I18N="$lang" "$build/epsilon.onboarding.two_binaries" &&
      save "$build/epsilon.onboarding.internal.bin" "$bin"
    status=$?
    # Heavy icons can overflow the 1 MB flash: such a build is left out of the
    # release. Not for the default theme, which must be complete.
    if [ $status -ne 0 ] && [ "$1" != "$default_theme" ] && grep -q "region .FLASH. overflowed" "$logs/$log.log"; then
      echo "  too big $1 n0100 $lang"
      too_big+=("$1 n0100 $lang")
    else
      report "$1 n0100 $lang" $status
    fi
  done
}

build_slots() { # <theme> <repo> <destination> <n0110|n0115>
  local build=output/release/device/$4-bootloader slots=$3/$4/slots
  local args=(MODEL="$4-bootloader" THEME_NAME="$1" THEME_REPO="$2")
  [ -f "$slots/epsilon.onboarding.B.bin.sha256" ] && return
  rm -rf "$build"
  run_make "$1.$4" "${args[@]}" "$build/apps/i18n.cpp" &&
    run_make "$1.$4" "${args[@]}" epsilon.onboarding.A.bin epsilon.onboarding.B.bin &&
    save "$build/epsilon.onboarding.A.bin" "$slots/epsilon.onboarding.A.bin" &&
    save "$build/epsilon.onboarding.B.bin" "$slots/epsilon.onboarding.B.bin"
  report "$1 $4" $?
}

# Bootloader and flashers: they don't depend on the theme
build_tools() { # <model>
  local build=output/release/device/$1 tools=(flasher.light flasher.verbose) tool dir
  [ "$1" != n0100 ] && tools+=(bootloader)
  rm -rf "$build"
  for tool in "${tools[@]}"; do
    dir=$out/$1/${tool%%.*}
    [ -f "$dir/$tool.bin.sha256" ] && continue
    run_make "tools.$1" MODEL="$1" "$build/apps/i18n.cpp" &&
      run_make "tools.$1" MODEL="$1" "$tool.bin" &&
      save "$build/$tool.bin" "$dir/$tool.bin"
    report "$1 $tool" $?
  done
}

for model in n0100 n0110 n0115; do
  build_tools "$model"
done

read -r default_theme _ <<< "${themes[0]}"
for i in "${!themes[@]}"; do
  read -r theme repo <<< "${themes[i]}"
  echo "[$((i + 1))/${#themes[@]}] $theme"
  dest=$out
  [ "$theme" != "$default_theme" ] && dest=$out/themes/$theme
  build_n0100 "$theme" "$repo" "$dest"
  build_slots "$theme" "$repo" "$dest" n0110
  build_slots "$theme" "$repo" "$dest" n0115
done

if [ ${#failed[@]} -gt 0 ]; then
  echo
  echo "${#failed[@]} build(s) failed, no manifest written. See $logs/, then run the script again:"
  printf '  %s\n' "${failed[@]}"
  exit 1
fi

# Same keys as the dev manifest, plus n0100 "languages" and "themes", where each
# theme has the same structure as the top level. Builds too big for the N0100 are
# not listed: a theme can miss some languages, or the whole "n0100" key.
python3 - "$out" "$version" "${languages[*]}" "${themes[@]:1}" <<'EOF_PY' || exit 1
import json, os, sys

out, version, languages, *themes = sys.argv[1:]


def path(name):
    if not os.path.isfile(os.path.join(out, name)):
        sys.exit(f"Missing file: {name}")
    return name


def models(prefix):
    entry = {}
    firmware = {lang: f"{prefix}n0100/firmware/epsilon.onboarding.{lang}.internal.bin" for lang in languages.split()}
    if prefix:
        firmware = {lang: name for lang, name in firmware.items() if os.path.isfile(os.path.join(out, name))}
    if firmware:
        internal = {"internal": path(firmware["en"])} if "en" in firmware else {}
        entry["n0100"] = {**internal, "languages": {lang: path(name) for lang, name in firmware.items()}}
    for model in ("n0110", "n0115"):
        entry[model] = {
            "bootloader": path(f"{model}/bootloader/bootloader.bin"),
            "slotA": path(f"{prefix}{model}/slots/epsilon.onboarding.A.bin"),
            "slotB": path(f"{prefix}{model}/slots/epsilon.onboarding.B.bin"),
        }
    return entry


names = [theme.split()[0] for theme in themes]
manifest = {"version": version, **models(""), "themes": {name: models(f"themes/{name}/") for name in names}}
with open(os.path.join(out, "manifest.json"), "w") as file:
    json.dump(manifest, file, indent=2)
EOF_PY

if [ ${#too_big[@]} -gt 0 ]; then
  echo
  echo "${#too_big[@]} build(s) too big for the N0100, left out of the release:"
  printf '  %s\n' "${too_big[@]}"
fi

cat <<EOF_HELP

Release $version is ready in $out ($(du -sh "$out" | cut -f1)).
To publish it, from a clone of AlphaNumworks/Alpha-Binaries:

  git pull
  rm -rf release && cp -r "$PWD/$out" release
  git add -A release && git commit -m "release: AlphaNumworks/Alpha@$version" && git push
EOF_HELP
