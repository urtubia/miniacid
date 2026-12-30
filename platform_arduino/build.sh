#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$(cd .. && pwd)
cache="$PWD/cache/$(sha256sum dependencies.lock | cut -d " " -f1)"
mkdir -p "$cache" output
out="$PWD/output"
lock="$PWD/dependencies.lock"
cd "$cache"
if [[ ! -f installed ]]; then
  while read -r digest name url; do
    file=${name##*/}
    if [[ $name == */* ]]; then file=${url##*/}; fi
    if [[ ! -f $file ]]; then
      curl -fsSL --retry 3 "$url" -o "$file.part"
      mv "$file.part" "$file"
    fi
    echo "$digest  $file" | sha256sum -c -
    case "$name" in
      cli) tar xzf "$file" arduino-cli ;;
      core) mkdir -p hardware/esp32; unzip -qo core -d hardware/esp32 ;;
      *.zip) unzip -qo "$file" -d libraries ;;
      esp32-arduino-libs) unzip -qo "$file" '*/esp32s3/*' -d sdk ;;
      *)
        dest="tools/$name"
        if [[ $name == */* ]]; then dest="data/packages/builtin/tools/$name"; fi
        mkdir -p "$dest"
        tar xzf "$file" --strip-components=1 -C "$dest"
        ;;
    esac
  done < "$lock"
  mv hardware/esp32/esp32-3.3.5 hardware/esp32/esp32
  echo '{"packages":[]}' >data/package_index.json
  echo '{"libraries":[]}' >data/library_index.json
  cp "$lock" installed
fi

docker run --rm --platform linux/amd64 --network none \
  -v "$PWD:/build" -v "$root:/miniacid:ro" -w /build \
  -e ARDUINO_DIRECTORIES_DATA=/build/data -e ARDUINO_DIRECTORIES_USER=/build \
  -e SOURCE_DATE_EPOCH=1704067200 \
  python:3.12-slim-bookworm@sha256:632b142d1919e68b62ff253ce73cec78dc0ea7ae7809f096f50e36311ac3d0b2 \
  ./arduino-cli compile --clean --jobs 4 --build-path /build/obj \
  --build-property runtime.tools.esp-x32.path=/build/tools/esp-x32 \
  --build-property runtime.tools.esptool_py.path=/build/tools/esptool_py \
  --build-property runtime.tools.esp32-arduino-libs.path=/build/sdk/esp32-arduino-libs \
  -b esp32:esp32:m5stack_cardputer:FlashSize=8M,PartitionScheme=default_8MB /miniacid

image=obj/miniacid.ino.merged.bin
[[ $(wc -c < "$image") -eq 8388608 ]] || { echo "Expected an 8 MB flash image" >&2; exit 1; }
check_segment() {
  local offset=$1 part=$2
  cmp -n "$(wc -c < "$part")" "$image" "$part" "$offset" 0
}
check_segment 0 obj/miniacid.ino.bootloader.bin
check_segment 32768 obj/miniacid.ino.partitions.bin
check_segment 57344 hardware/esp32/esp32/tools/partitions/boot_app0.bin
check_segment 65536 obj/miniacid.ino.bin
cp "$image" "$out/miniacid-cardputer.bin"
cd "$out"
sha256sum miniacid-cardputer.bin | tee miniacid-cardputer.bin.sha256
