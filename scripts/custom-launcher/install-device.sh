#!/usr/bin/env bash
set -euo pipefail

launcher=/usr/share/APPLaunch/bin/M5CardputerZero-APPLaunch
backup=$launcher.original
service=APPLaunch.service
dropin="$HOME/.config/systemd/user/$service.d/90-zero-grid.conf"
directory=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
candidate="$directory/M5CardputerZero-APPLaunch"
override=$'[Service]\nEnvironment=ZERO_HOME_LAYOUT=grid'

fail() { printf '%s\n' "$*" >&2; exit 1; }

[[ $(id -u) != 0 && $(uname -m) == aarch64 ]] ||
    fail "Run as the normal launcher user on the ARM64 Cardputer, without sudo."
[[ -f "$candidate" && -x "$directory/rollback-device.sh" ]] ||
    fail "Extract the full ARM64 archive before installing."
(cd "$directory" && sha256sum --check SHA256SUMS)
file -b "$candidate" | grep -q 'ELF 64-bit.*ARM aarch64' ||
    fail "The package must contain a Linux ARM64 executable."
[[ -f "$launcher" && ! -L "$launcher" ]] || fail "Stock launcher path is missing or is a symlink."
systemctl --user is-active --quiet "$service" || fail "Start the original launcher service before installing."
start=$(systemctl --user show -p ExecStart --value "$service")
[[ $start == *"path=$launcher ;"* ]] || fail "Restore the stock service executable path before installing."
if [[ -e "$dropin" || -L "$dropin" ]]; then
    [[ -f "$dropin" && ! -L "$dropin" && $(cat -- "$dropin") == "$override" ]] ||
        fail "Existing override differs. Recover from the old override first."
fi

stock_hash=$(dpkg-query --control-show applaunch md5sums |
    awk -v file="${launcher#/}" '$2 == file { print $1 }')
[[ $stock_hash =~ ^[[:xdigit:]]{32}$ ]] || fail "Cannot identify the installed stock launcher."
sudo -v
if ! sudo test -e "$backup"; then
    current_hash=$(md5sum -- "$launcher")
    [[ ${current_hash%% *} == "$stock_hash" ]] ||
        fail "The installed executable is already modified and an original backup is missing."
    sudo cp -a --no-clobber -- "$launcher" "$backup"
fi
backup_hash=$(sudo md5sum -- "$backup")
[[ ${backup_hash%% *} == "$stock_hash" ]] ||
    fail "The backup does not match the installed stock package. No launcher files were changed."

mkdir -p -- "$(dirname -- "$dropin")"
staged=$(sudo mktemp "$launcher.grid.XXXXXX")
cleanup() {
    status=$?
    sudo rm -f -- "$staged"
    if (( status != 0 )) && [[ ${service_stopped:-} == yes ]]; then
        printf 'Installation failed. Restoring the original launcher.\n' >&2
        bash "$directory/rollback-device.sh" ||
            printf 'Automatic rollback failed. Keep SSH open and run rollback-device.sh again.\n' >&2
    fi
}
trap cleanup EXIT
sudo install -m755 -- "$candidate" "$staged"
systemctl --user stop "$service"
service_stopped=yes
sudo mv -fT -- "$staged" "$launcher"
printf '%s\n' "$override" > "$dropin"
systemctl --user daemon-reload
systemctl --user start "$service"
systemctl --user is-active --quiet "$service"
printf 'Zero Grid started. Check the LCD. Run bash rollback-device.sh to restore the original.\n'
