#!/bin/bash
##
## Build a release of alpha : theme + langs.
##
## Usage:
##    ./scripts/build-release.sh               one line per build
##    ./scripts/build-release.sh --dashboard   full screen, with gauges and stats
##

set -uo pipefail
cd "$(dirname "$0")/.." || exit 1

dashboard=
case "${1:-}" in
  '') ;;
  --dashboard) dashboard=1 ;;
  *) echo "Usage: $0 [--dashboard]" >&2; exit 1 ;;
esac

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
  docker build --network host -t alpha-build scripts || exit 1
  tty=()
  [ -t 0 ] && [ -t 1 ] && tty=(-it)
  exec docker run --rm --init --network host "${tty[@]}" -u "$(id -u):$(id -g)" -v "$PWD:$PWD" -w "$PWD" alpha-build scripts/build-release.sh "$@"
fi

version=$(git rev-parse HEAD | head -c 7)
out=binpacks/$version/release
logs=binpacks/$version/logs
mkdir -p "$out" "$logs"
failed=()
too_big=()

## Display

bold='' dim='' red='' green='' yellow='' cyan='' reset='' tty=
if [ -t 1 ]; then
  tty=1
  bold=$'\e[1m' dim=$'\e[2m' reset=$'\e[0m'
  red=$'\e[31m' green=$'\e[32m' yellow=$'\e[33m' cyan=$'\e[36m'
else
  dashboard=
fi

flash_size=$((1024 * 1024)) # n0100
total=$((8 + ${#themes[@]} * (${#languages[@]} + 2))) # 8 = build_tools
finished=0
theme=''
current='' current_model='' current_log='' started=0
flash_used=0 flash_name=''
size=$(du -sh "$out" | cut -f1)
timed=0 timed_seconds=0 # theme builds only: the tools are much faster
make_pid=''
declare -A state=() # build name -> ok, cached, big or fail
declare -A count=([ok]=0 [cached]=0 [big]=0 [fail]=0)
declare -A last_lines=() # model -> log length of its last build, to estimate the next one

# These helpers return their result in REPLY

format_time() { # <seconds>
  if [ "$1" -ge 3600 ]; then
    printf -v REPLY '%d:%02d:%02d' $(($1 / 3600)) $(($1 / 60 % 60)) $(($1 % 60))
  else
    printf -v REPLY '%02d:%02d' $(($1 / 60)) $(($1 % 60))
  fi
}

time_left() {
  REPLY='--:--'
  [ "$timed" -gt 0 ] && format_time $((timed_seconds * (total - finished) / timed))
}

gauge() { # <value> <max> <color>
  local width=40 filled full empty
  filled=$(($2 > 0 ? $1 * width / $2 : 0))
  [ "$filled" -gt "$width" ] && filled=$width
  printf -v full '%*s' "$filled" ''
  printf -v empty '%*s' $((width - filled)) ''
  REPLY="$3${full// /█}$reset$dim${empty// /░}$reset"
}

cell() { # <build name>
  case "${state[$1]:-}" in
    ok) REPLY="$green■$reset" ;;
    cached) REPLY="$dim$green■$reset" ;;
    big) REPLY="$yellow▲$reset" ;;
    fail) REPLY="$red✘$reset" ;;
    *) if [ "$1" = "$current" ]; then REPLY="$bold$cyan▶$reset"; else REPLY="$dim·$reset"; fi ;;
  esac
}

draw() {
  local lines=() line height elapsed entry name lang written=0 expected color
  height=$(stty size 2> /dev/null | cut -d' ' -f1)

  format_time "$SECONDS"; elapsed=$REPLY
  time_left
  lines+=("$bold${cyan}ALPHA$reset$bold release $version$reset   elapsed $bold$elapsed$reset   left ~$bold$REPLY$reset   size $bold$size$reset" '')

  gauge "$finished" "$total" "$green"
  lines+=("Total    $REPLY $bold$((finished * 100 / total))%$reset ($finished/$total)")

  # Only an estimate: never show a running build as finished
  [ -f "$current_log" ] && written=$(wc -l < "$current_log")
  expected=${last_lines[$current_model]:-0}
  [ "$written" -ge "$expected" ] && written=$((expected * 99 / 100))
  gauge "$written" "$expected" "$cyan"
  line="Build    $REPLY $bold$current$reset"
  format_time $((SECONDS - started))
  lines+=("$line $REPLY")

  color=$green
  [ "$flash_used" -gt $((flash_size * 99 / 100)) ] && color=$yellow
  gauge "$flash_used" "$flash_size" "$color"
  line="Flash    $REPLY "
  [ -n "$flash_name" ] && line+="$(((flash_size - flash_used) / 1024)) KB left $dim(n0100 $flash_name)$reset"
  lines+=("$line")

  line=$(tail -n 20 "$current_log" 2> /dev/null | grep -E '^[A-Z0-9]+ +[A-Za-z0-9_./-]+$' | tail -1)
  lines+=("         $dim$line$reset" '')
  lines+=("$green■ ok ${count[ok]}$reset   $dim$green■ already built ${count[cached]}$reset   $yellow▲ too big ${count[big]}$reset   $red✘ failed ${count[fail]}$reset" '')

  printf -v line '%-20s' ''
  for lang in "${languages[@]}"; do line+="$lang "; done
  lines+=("$dim$line  n0110  n0115$reset")
  for entry in "${themes[@]}"; do
    name=${entry%% *}
    printf -v line '%-20s' "$name"
    [ "$name" = "$theme" ] && line=$bold$line$reset
    for lang in "${languages[@]}"; do cell "$name n0100 $lang"; line+="$REPLY  "; done
    cell "$name n0110"; line+="  $REPLY"
    cell "$name n0115"; line+="      $REPLY"
    lines+=("$line")
  done

  printf '\e[H'
  printf '%s\e[K\n' "${lines[@]:0:${height:-24} - 1}"
  printf '\e[J'
}

open_dashboard() { # other screen, no cursor, no line wrapping
  [ -n "$dashboard" ] && printf '\e[?1049h\e[?25l\e[?7l'
}

close_dashboard() {
  [ -n "$dashboard" ] && printf '\e[?7h\e[?25h\e[?1049l'
  dashboard=
}

on_exit() {
  [ -n "$make_pid" ] && kill "$make_pid" 2> /dev/null
  close_dashboard
}
trap on_exit EXIT
trap 'exit 130' INT TERM

section() { # <title>
  [ -n "$dashboard" ] && return
  time_left
  printf '\n%s%s%s  %s%d%%, ~%s left%s\n' "$bold$cyan" "$1" "$reset" "$dim" $((finished * 100 / total)) "$REPLY" "$reset"
}

begin() { # <build name> <model> <log name>
  current=$1 current_model=$2 current_log=$logs/$3.log started=$SECONDS
  rm -f "$current_log"
  [ -n "$tty" ] && [ -z "$dashboard" ] && printf '  %s▶ %s%s' "$cyan" "${1#"$theme "}" "$reset"
}

finish() { # <build name> <ok|cached|big|fail> [detail]
  local symbol color text=''
  state[$1]=$2
  count[$2]=$((count[$2] + 1))
  finished=$((finished + 1))
  case $2 in
    ok) symbol=✔ color=$green ;;
    cached) symbol=✔ color=$dim$green text='already built' ;;
    big) symbol=▲ color=$yellow text='too big' too_big+=("$1") ;;
    fail) symbol=✘ color=$red text='FAILED' failed+=("$1") ;;
  esac
  if [ "$2" != cached ]; then
    last_lines[$current_model]=$(wc -l < "$current_log")
    size=$(du -sh "$out" | cut -f1)
    [ -n "$theme" ] && timed=$((timed + 1)) timed_seconds=$((timed_seconds + SECONDS - started))
  fi
  current=''
  [ -n "$dashboard" ] && return
  [ -n "$tty" ] && printf '\r\e[K'
  printf '  %s%s %-22s%s' "$color" "$symbol" "${1#"$theme "}" "$reset"
  if [ "$2" != cached ]; then
    format_time $((SECONDS - started))
    printf ' %s%s%s' "$dim" "$REPLY" "$reset"
  fi
  [ -n "${3:-}" ] && text="${text:+$text, }$3"
  printf '  %s%s%s\n' "$color" "$text" "$reset"
}

## Builds

run_make() { # <make arguments...>
  local status
  if [ -z "$dashboard" ]; then
    make -j"$(nproc)" "$@" >> "$current_log" 2>&1
    return
  fi
  make -j"$(nproc)" "$@" >> "$current_log" 2>&1 &
  make_pid=$!
  while kill -0 "$make_pid" 2> /dev/null; do
    draw
    sleep 0.3
  done
  wait "$make_pid"
  status=$?
  make_pid=''
  return $status
}

# save <built file> <destination>: the checksum comes last, it marks the file as done
save() {
  mkdir -p "$(dirname "$2")" && cp "$1" "$2" && shasum -a 256 -b "$2" > "$2.sha256"
}

finish_status() { # <build name> <exit status>
  if [ "$2" -eq 0 ]; then finish "$1" ok; else finish "$1" fail; fi
}

build_n0100() { # <theme> <repo> <destination>
  local build=output/release/device/n0100 lang bin name status overflow
  local args=(MODEL=n0100 THEME_NAME="$1" THEME_REPO="$2")
  rm -rf "$build"
  for lang in "${languages[@]}"; do
    name="$1 n0100 $lang"
    bin=$3/n0100/firmware/epsilon.onboarding.$lang.internal.bin
    [ -f "$bin.sha256" ] && finish "$name" cached && continue
    begin "$name" n0100 "$1.n0100.$lang"
    # make doesn't see language changes, and i18n must be generated before the rest
    rm -f "$build"/apps/i18n.*
    run_make "${args[@]}" EPSILON_I18N="$lang" "$build/apps/i18n.cpp" &&
      run_make "${args[@]}" EPSILON_I18N="$lang" "$build/epsilon.onboarding.two_binaries" &&
      save "$build/epsilon.onboarding.internal.bin" "$bin"
    status=$?
    overflow=$(grep -oE 'region .FLASH. overflowed by [0-9]+' "$current_log" | grep -oE '[0-9]+$')
    if [ $status -eq 0 ]; then
      flash_used=$(stat -c %s "$bin") flash_name="$1 $lang"
      finish "$name" ok "$(((flash_size - flash_used) / 1024)) KB left"
    elif [ -n "$overflow" ] && [ "$1" != "$default_theme" ]; then
      # Left out of the release. The default theme must be complete.
      finish "$name" big "+$overflow bytes"
    else
      finish "$name" fail "${overflow:+too big, +$overflow bytes}"
    fi
  done
}

build_slots() { # <theme> <repo> <destination> <n0110|n0115>
  local build=output/release/device/$4-bootloader slots=$3/$4/slots
  local args=(MODEL="$4-bootloader" THEME_NAME="$1" THEME_REPO="$2")
  [ -f "$slots/epsilon.onboarding.B.bin.sha256" ] && finish "$1 $4" cached && return
  begin "$1 $4" "$4" "$1.$4"
  rm -rf "$build"
  run_make "${args[@]}" "$build/apps/i18n.cpp" &&
    run_make "${args[@]}" epsilon.onboarding.A.bin epsilon.onboarding.B.bin &&
    save "$build/epsilon.onboarding.A.bin" "$slots/epsilon.onboarding.A.bin" &&
    save "$build/epsilon.onboarding.B.bin" "$slots/epsilon.onboarding.B.bin"
  finish_status "$1 $4" $?
}

# Bootloader and flashers: they don't depend on the theme
build_tools() { # <model>
  local build=output/release/device/$1 tools=(flasher.light flasher.verbose) tool dir
  [ "$1" != n0100 ] && tools+=(bootloader)
  rm -rf "$build"
  for tool in "${tools[@]}"; do
    dir=$out/$1/${tool%%.*}
    [ -f "$dir/$tool.bin.sha256" ] && finish "$1 $tool" cached && continue
    begin "$1 $tool" "$1 $tool" "tools.$1.$tool"
    run_make MODEL="$1" "$build/apps/i18n.cpp" &&
      run_make MODEL="$1" "$tool.bin" &&
      save "$build/$tool.bin" "$dir/$tool.bin"
    finish_status "$1 $tool" $?
  done
}

open_dashboard
section 'Bootloaders and flashers'
for model in n0100 n0110 n0115; do
  build_tools "$model"
done

read -r default_theme _ <<< "${themes[0]}"
for i in "${!themes[@]}"; do
  read -r theme repo <<< "${themes[i]}"
  section "[$((i + 1))/${#themes[@]}] $theme"
  dest=$out
  [ "$theme" != "$default_theme" ] && dest=$out/themes/$theme
  build_n0100 "$theme" "$repo" "$dest"
  build_slots "$theme" "$repo" "$dest" n0110
  build_slots "$theme" "$repo" "$dest" n0115
done

close_dashboard
format_time "$SECONDS"
echo
echo "${bold}Finished in $REPLY$reset: $green${count[ok]} built$reset, ${count[cached]} already built, $yellow${count[big]} too big$reset, $red${count[fail]} failed$reset"

if [ ${#failed[@]} -gt 0 ]; then
  echo
  echo "$bold$red${#failed[@]} build(s) failed, no manifest written.$reset See $logs/, then run the script again:"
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
  echo "$bold$yellow${#too_big[@]} build(s) too big for the N0100, left out of the release:$reset"
  printf '  %s\n' "${too_big[@]}"
fi

cat <<EOF_HELP

$bold${green}Release $version is ready$reset in $out ($(du -sh "$out" | cut -f1)).
To publish it, from a clone of AlphaNumworks/Alpha-Binaries:

  git pull
  rm -rf release && cp -r "$PWD/$out" release
  git add -A release && git commit -m "release: AlphaNumworks/Alpha@$version" && git push
EOF_HELP
