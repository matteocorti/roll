#!/bin/sh
# Build and publish the committed roll sources. Never push local commits.
set -eu

fail() {
    printf 'Error: %s\n' "$*" >&2
    exit 1
}

usage() {
    echo 'Usage: ./utils/publish.sh [--dry-run]'
    echo 'Build and test HEAD, preview the release, then ask before publishing.'
    echo '--dry-run runs locally without contacting GitHub or creating a tag.'
}

case "$#:${1-}" in
    0:) dry_run=no ;;
    1:--dry-run) dry_run=yes ;;
    1:-h|1:--help) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
esac

cd "$(dirname "$0")/.."
root=$(pwd -P)
commit=$(git rev-parse --verify HEAD)
if [ -n "$(git status --porcelain --untracked-files=normal)" ]; then
    echo 'Warning: uncommitted changes are excluded. Building HEAD only.' >&2
fi

# Regenerate from the exact revision being released, without touching
# the developer's configured build or reusing a stale tarball.
build=$(mktemp -d "${TMPDIR:-/tmp}/roll-release.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
trap 'exit 1' HUP INT TERM
git archive --format=tar -o "$build/source.tar" "$commit"
cd "$build"
tar -xf source.tar
./regen.sh
./configure
version=$(cat VERSION)
grep -Fxq "VERSION=$version" Makefile.am || fail 'Version mismatch in Makefile.am and configure.ac'
tag="v$version"
archive="roll-$version.tar.gz"

grep -Fq ".TH roll 1 $(date +%Y-%m-%d) " roll.1 || fail 'Check the generated manual date'
year=$(date +%Y)
for file in COPYRIGHT roll.c roll.h parser.y scanner.l; do
    grep -Eq "Copyright [(]c[)] 2005-${year}[[:space:]]+Matteo Corti" "$file" ||
        fail "Update the copyright year in $file"
done
echo 'Manual date and copyright years OK'

make check
make dist
test -s "$archive" || fail "Missing $archive"
tar -tzf "$archive" >/dev/null
cp "$archive" "$root/$archive"

test -s RELEASE_NOTES.md || fail 'Missing release notes'
printf '\nRelease %s at %s\nArchive: %s/%s\n\n' "$tag" "$commit" "$root" "$archive"
cat RELEASE_NOTES.md
if grep -qi '^## Unreleased' RELEASE_NOTES.md; then
    echo 'Warning: RELEASE_NOTES.md still contains an Unreleased heading.' >&2
fi
if [ "$dry_run" = yes ]; then
    echo 'Dry run complete. Nothing published.'
    exit 0
fi

cd "$root"
command -v gh >/dev/null || fail 'Install the GitHub CLI (gh) to publish'
printf '\nPublish %s with the notes above? [y/N] ' "$tag"
read -r answer || exit 1
case "$answer" in
    y|Y|yes|YES) ;;
    *) echo 'Cancelled.'; exit 0 ;;
esac

# GitHub ignores --target when the tag already exists.
existing=$(git ls-remote --tags origin "refs/tags/$tag")
test -z "$existing" || fail "$tag already exists on origin"
gh release create "$tag" --target "$commit" --title "roll-$version" \
    --notes-file "$build/RELEASE_NOTES.md" "$build/$archive"
git fetch origin "refs/tags/$tag:refs/tags/$tag" ||
    fail "Published $tag, but could not fetch the new tag"
