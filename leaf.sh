#!/bin/zsh
# Helpers for the extracted Leaf kit on a Mac. No device is opened by default.
set -eu
cd "${0:a:h}"
usage() {
  cat <<'HELP'
Leaf | run from the extracted Leaf-Kit folder
  zsh leaf.sh verify              Check original kit files before editing
  zsh leaf.sh ports               List Mac USB serial ports without opening them
  zsh leaf.sh desk PORT           Build Leaf Desk.app for PORT without launching
  zsh leaf.sh backup PORT         Read all flash into a private file in your home folder
  zsh leaf.sh flash PORT          Install the supplied firmware after confirmation
  zsh leaf.sh flash PORT built    Use a new build from zsh tools/board.sh
Use the full /dev/cu.… path. See BUILD-LEAF.md before using backup or flash.
HELP
}
case "${1:-help}" in
  help|-h|--help) usage; exit 0 ;;
  verify) shasum -a 256 --quiet -c SHA256SUMS && echo 'Leaf kit files verified.'; exit $? ;;
  ports)
    ports=(/dev/cu.usb*(N) /dev/cu.wch*(N) /dev/cu.SLAB*(N))
    if (( ${#ports} )); then printf '%s\n' "${ports[@]}"; else echo 'No matching USB serial ports.'; fi
    exit 0 ;;
  desk|flash|backup) ;;
  *) usage >&2; exit 2 ;;
esac
port="${2:-}"
if [[ ! "$port" =~ '^/dev/cu[.](usb|wch|SLAB)[a-zA-Z0-9._-]+$' ]] || (( $# > 3 )) ||
    [[ $# -eq 3 && ( $1 != flash || $3 != built ) ]]; then
  usage >&2
  exit 2
fi
if [[ $1 == desk ]]; then
  LEAF_PORT="$port" zsh tools/companion.sh
  echo "Built Leaf Desk.app for $port. Open the app when the board is ready."
  exit 0
fi
[[ -c "$port" ]] || { echo "USB serial port unavailable. Run zsh leaf.sh ports." >&2; exit 2; }
tool=.venv/bin/esptool
[[ -x "$tool" ]] || { echo 'Install esptool in .venv as shown in BUILD-LEAF.md.' >&2; exit 2; }
baud="${LEAF_BAUD:-460800}"
args=(--chip esp32s3 --port "$port" --baud "$baud")
if [[ $1 == backup ]]; then
  umask 077
  dir=$(mktemp -d "$HOME/Leaf-backup.XXXXXXXX")
  "$tool" "${args[@]}" read-flash 0 ALL "$dir/board.bin"
  size=$(stat -f%z "$dir/board.bin")
  [[ "$size" == 16777216 ]] || { echo "Expected 16 MiB, got $size bytes. Check the board before proceeding." >&2; exit 1; }
  echo "Backup saved to $dir/board.bin. Keep this private."
  exit 0
fi
src=firmware
if [[ "${3:-}" == built ]]; then
  src=build/leaf-board
  shasum -a 256 --quiet -c <(grep '  firmware/boot_app0.bin$' SHA256SUMS)
else
  shasum -a 256 --quiet -c <(grep '  firmware/' SHA256SUMS)
fi
for name in "$src"/Leaf.ino{.bootloader,.partitions,}.bin firmware/boot_app0.bin; do
  [[ -s "$name" ]] || { echo "Missing $name" >&2; exit 2; }
done
echo "Target $port | Waveshare ESP32-S3-Touch-LCD-1.28, 16 MB | files from $src"
echo "This replaces the bootloader, partitions and app. Settings may be lost. Quit Leaf Desk first."
read -r "answer?Type FLASH to install, or press Return to cancel > "
[[ "$answer" == FLASH ]] || { echo 'Canceled.'; exit 1; }
"$tool" "${args[@]}" write-flash \
  0x0 "$src/Leaf.ino.bootloader.bin" 0x8000 "$src/Leaf.ino.partitions.bin" \
  0xe000 firmware/boot_app0.bin 0x10000 "$src/Leaf.ino.bin"
