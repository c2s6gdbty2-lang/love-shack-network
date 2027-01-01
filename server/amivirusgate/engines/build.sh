#!/bin/bash
# build.sh OUT - builds amiscan and avgunpack from the pinned AmiScan commit.
# Needs git, gcc and Go (set GO=/path/to/go).
set -euo pipefail
COMMIT=4d5dc68a598c6e5fc9eaa4164cde6199585e253f
H=$(dirname "$(realpath "$0")"); OUT=$(realpath -m "$1"); GO=${GO:-go}
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
git init -q "$W"; cd "$W"
git fetch -q --depth 1 https://github.com/creep-ltx/amiscan "$COMMIT"
git checkout -q FETCH_HEAD
[ "$(git rev-parse HEAD)" = "$COMMIT" ]
cp "$H/avgunpack/diz_avg.go" internal/diz/avg.go
mkdir cmd/avgunpack; cp "$H/avgunpack/main.go" cmd/avgunpack/
export CGO_ENABLED=1 GOFLAGS=-mod=readonly
mkdir -p "$OUT"
for p in amiscan avgunpack; do
  "$GO" build -trimpath -buildvcs=false -tags osusergo,netgo \
    -ldflags '-s -w -linkmode external -extldflags "-static"' -o "$OUT/$p" ./cmd/$p
done
"$GO" vet ./cmd/avgunpack
sha256sum "$OUT/amiscan" "$OUT/avgunpack"
