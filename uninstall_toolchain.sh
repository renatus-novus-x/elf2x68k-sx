#!/bin/bash
# usage: uninstall_toolchain.sh <elf2x68k-dir>
# Remove exactly the files prepare_toolchain.sh added to your
# elf2x68k, as recorded in .elf2x68k-sx-xclib-manifest there.
# Files that were already present before preparation (including
# an XC environment you installed yourself) are never touched:
# without a manifest, this script does nothing.
set -e
DIR=$1
[ -n "$DIR" ] || { echo "usage: $0 <elf2x68k-dir>" >&2; exit 2; }
MANIFEST="$DIR/.elf2x68k-sx-xclib-manifest"
if [ ! -f "$MANIFEST" ]; then
  echo "No manifest in $DIR; nothing was added by prepare_toolchain.sh, nothing to remove"
  exit 0
fi
while IFS= read -r f; do
  rm -f "$DIR/$f"
done < "$MANIFEST"
# Remove directories left empty by the removal (xc-elf/, download/, ...)
find "$DIR/xc-elf" "$DIR/download" -depth -type d -empty -delete 2>/dev/null || true
rm -f "$MANIFEST"
echo "Removed the XC environment files added to $DIR"
