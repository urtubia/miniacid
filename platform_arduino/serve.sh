#!/usr/bin/env bash
set -euo pipefail

usage() {
  echo "Usage: $0 [--bind IP] [--port PORT] [--cert CERT.pem --key KEY.pem]"
  echo "Defaults to http://127.0.0.1:8080. Use --bind 0.0.0.0 to listen on all IPv4 interfaces."
}

bind=127.0.0.1
port=8080
cert=
key=
while (( $# )); do
  case "$1" in
    --bind) bind=${2:?Missing bind address} ;;
    --port) port=${2:?Missing port} ;;
    --cert) cert=${2:?Missing certificate} ;;
    --key) key=${2:?Missing key} ;;
    -h|--help) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
  esac
  shift 2
done
if [[ ! $bind =~ ^([0-9]{1,3}\.){3}[0-9]{1,3}$ || ! $port =~ ^[1-9][0-9]{0,4}$ ]] || (( port > 65535 )); then
  echo "Expected an IPv4 address and a port from 1 to 65535." >&2
  exit 2
fi
for octet in ${bind//./ }; do
  if (( 10#$octet > 255 )); then echo "Invalid IPv4 address" >&2; exit 2; fi
done

scheme=http
args=(--rm --init --read-only --publish "$bind:$port:8080")
if [[ -n $cert || -n $key ]]; then
  if [[ ! -f $cert || ! -f $key ]]; then
    echo "HTTPS requires both --cert and --key files." >&2
    exit 2
  fi
  scheme=https
  args+=(-v "$(realpath "$cert"):/cert.pem:ro" -v "$(realpath "$key"):/key.pem:ro" -e HTTPS=1)
fi

cd "$(dirname "$0")"
mkdir -p output
docker build --platform linux/amd64 -t miniacid-flasher ./flasher
host=$bind
if [[ $bind == 0.0.0.0 ]]; then host=localhost; fi
echo "MiniAcid firmware server on $bind:$port — open $scheme://$host:$port/"
if [[ $scheme == http && $bind != 127.* ]]; then
  echo "Remote USB flashing requires trusted HTTPS or a localhost tunnel."
fi
exec docker run --platform linux/amd64 "${args[@]}" -v "$PWD/output:/firmware:ro" miniacid-flasher
