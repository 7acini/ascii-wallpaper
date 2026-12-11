#!/usr/bin/env bash
set -euo pipefail

script_directory="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_directory="$(dirname -- "$script_directory")"
binary_path="${1:-$project_directory/build/ascii-wallpapers}"
install_directory="$HOME/.local/lib/ascii-wallpapers"
unit_directory="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user"

if [[ ! -x "$binary_path" ]]; then
    printf 'Compile o aplicativo primeiro: cmake --build build\n' >&2
    exit 1
fi

# Stage a complete replacement before stopping an existing installation.
install -d "$install_directory" "$unit_directory"
install -m 755 "$binary_path" "$install_directory/ascii-wallpapers.new"
if systemctl --user is-active --quiet ascii-wallpapers.service; then
    systemctl --user stop ascii-wallpapers.service
fi
mv -- "$install_directory/ascii-wallpapers.new" "$install_directory/ascii-wallpapers"
install -m 644 "$project_directory/packaging/ascii-wallpapers.service" "$unit_directory/ascii-wallpapers.service"
systemd-analyze --user verify "$unit_directory/ascii-wallpapers.service"
systemctl --user daemon-reload
systemctl --user enable --now ascii-wallpapers.service
printf 'Serviço instalado e habilitado para a sessão KDE.\n'
systemctl --user --no-pager status ascii-wallpapers.service
