#!/bin/sh
# Put the committed server on your Docker host. Usage: sh scripts/deploy.sh
# Settings in scripts/deploy.env (never committed):
#   HOST=user@host  REGISTRY=host:5000  LIVE=http://host:8095
#   DIR=/opt/apps/m5petstick  KNOWN_HOSTS=/path/to/known_hosts
# Builds here, never on the host. Copies the data folder first; goes back to the old image if /health fails.
# Needs: cargo-zigbuild, podman (or DOCKER=docker), the musl target.
set -eu
repo=$(cd "$(dirname "$0")/.." && pwd)
cd "$repo"
. scripts/deploy.env
export PATH="$HOME/.cargo/bin:$PATH"
DOCKER=${DOCKER:-podman}
DIR=${DIR:-/opt/apps/m5petstick}
image=$REGISTRY/m5petstick
on_host() { ssh -o BatchMode=yes ${KNOWN_HOSTS:+-o "UserKnownHostsFile=$KNOWN_HOSTS"} "$HOST" "$@"; }
[ -z "$(git status --porcelain -- server core design)" ] || { echo "deploy: commit first" >&2; exit 1; }
tag=$(git rev-parse --short=7 HEAD)
on_host true || { echo "deploy: ssh to $HOST failed; nothing was built or changed" >&2; exit 1; }
(cd server && cargo zigbuild -j 2 --release --target x86_64-unknown-linux-musl)
ctx=$(mktemp -d)
trap 'rm -rf "$ctx"' EXIT
cp server/Dockerfile server/target/x86_64-unknown-linux-musl/release/petstick "$ctx/"
"$DOCKER" build --platform linux/amd64 -t "$image:$tag" "$ctx"
"$DOCKER" push "$image:$tag"
on_host "mkdir -p $DIR/data $DIR/backups && chown 1000:1000 $DIR/data $DIR/backups"
on_host "cat > $DIR/compose.yml" < server/compose.yml
on_host "docker pull -q $image:$tag"
# The way back: the image that runs now, and the data as it is.
# Whole or not at all, and the old server starts again if the copy fails.
stamp=$(date -u +%Y%m%dT%H%M%SZ)
on_host "cd $DIR && if docker inspect petstick >/dev/null 2>&1; then docker tag \$(docker inspect -f '{{.Image}}' petstick) $image:prev && docker compose stop petstick && { tar czf backups/before.part data && mv backups/before.part backups/before-$stamp-$tag.tar.gz || { rm -f backups/before.part; docker compose start petstick; exit 1; }; } && ls -t backups/before-*.tar.gz | tail -n +6 | xargs -r rm --; fi"
up() { on_host "cd $DIR && echo PETSTICK_IMAGE=$1 > .env && docker compose up -d"; }
healthy() {
  [ "$(on_host "docker inspect -f '{{.Config.Image}}' petstick")" = "$image:$tag" ] || return 1
  for _ in 1 2 3 4 5 6 7 8 9 10; do
    sleep 3
    curl -fs "$LIVE/health" >/dev/null && return 0
  done
  return 1
}
if up "$image:$tag" && healthy; then echo "deploy $tag: live"; exit 0; fi
echo "deploy $tag: not healthy" >&2
on_host "docker logs --tail 30 petstick" >&2 || true
on_host "docker image inspect $image:prev >/dev/null 2>&1" && up "$image:prev"
exit 1
