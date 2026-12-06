#!/usr/bin/env bash
set -euo pipefail

launcher=/usr/share/APPLaunch/bin/M5CardputerZero-APPLaunch
backup=$launcher.original
service=APPLaunch.service
dropin="$HOME/.config/systemd/user/$service.d/90-zero-grid.conf"
override=$'[Service]\nEnvironment=ZERO_HOME_LAYOUT=grid'

fail() { printf '%s\n' "$*" >&2; exit 1; }

[[ $(id -u) != 0 && $(uname -m) == aarch64 ]] ||
    fail "Run as the normal launcher user on the ARM64 Cardputer, without sudo."
sudo -v
sudo test -s "$backup" || fail "Original backup missing. The launcher was left running."
stock_hash=$(dpkg-query --control-show applaunch md5sums |
    awk -v file="${launcher#/}" '$2 == file { print $1 }')
backup_hash=$(sudo md5sum -- "$backup")
[[ $stock_hash =~ ^[[:xdigit:]]{32}$ && ${backup_hash%% *} == "$stock_hash" ]] ||
    fail "The backup does not match the installed stock package. The launcher was left running."
if [[ -e "$dropin" || -L "$dropin" ]]; then
    [[ -f "$dropin" && ! -L "$dropin" && $(cat -- "$dropin") == "$override" ]] ||
        fail "Existing override differs. See the manual recovery guide."
fi

staged=$(sudo mktemp "$launcher.restore.XXXXXX")
trap 'sudo rm -f -- "$staged"' EXIT
sudo cp -a -- "$backup" "$staged"
systemctl --user stop "$service"
sudo mv -fT -- "$staged" "$launcher"
rm -f -- "$dropin"
systemctl --user daemon-reload
systemctl --user start "$service"
systemctl --user is-active --quiet "$service"
printf 'Original launcher restored. The backup was retained. Check the LCD.\n'
