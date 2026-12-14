#!/bin/sh
# Build release artifacts: tarball, .deb, AppImage.
# Usage: ./scripts/release.sh [tarball|deb|appimage|all]

set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"

VERSION=$(sed -n "s/^  version: '\\(.*\\)',/\\1/p" meson.build | head -1)
DISTDIR="${ROOT}/dist"
JOB=${1:-all}

mkdir -p "$DISTDIR"

do_tarball() {
  stage=$(mktemp -d)
  name="code-it-${VERSION}"
  mkdir -p "${stage}/${name}"
  # The file list is git's, and tar reads those paths from this tree, so an
  # uncommitted packaging change is in the tarball. Ignored build output stays out.
  git ls-files -co --exclude-standard -z |
    tar --null -T - -cf - |
    tar -C "${stage}/${name}" -xf -
  tar -C "$stage" -cJf "${DISTDIR}/${name}.tar.xz" "$name"
  rm -rf "$stage"
  echo "tarball: ${DISTDIR}/${name}.tar.xz"
}

do_deb() {
  dpkg-buildpackage -us -uc -b --no-sign
  mkdir -p "$DISTDIR"
  for f in "${ROOT}/../code-it_${VERSION}"-*.deb \
           "${ROOT}/../code-it-dbgsym_${VERSION}"-*.deb; do
    [ -e "$f" ] || continue
    mv -f "$f" "$DISTDIR/"
    echo "deb: $DISTDIR/$(basename "$f")"
  done
  for f in "${ROOT}/../code-it_${VERSION}"-*.buildinfo \
           "${ROOT}/../code-it_${VERSION}"-*.changes; do
    [ -e "$f" ] || continue
    rm -f "$f"
  done
}

do_appimage() {
  if ! command -v linuxdeploy >/dev/null 2>&1; then
    echo "linuxdeploy not on PATH; skip AppImage." >&2
    echo "See INSTALL.md." >&2
    return 0
  fi
  APPDIR="${ROOT}/build/AppDir"
  rm -rf "$APPDIR"
  meson setup "${ROOT}/build-appimage" "$ROOT" --prefix=/usr
  meson compile -C "${ROOT}/build-appimage"
  DESTDIR="$APPDIR" meson install -C "${ROOT}/build-appimage"
  export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"
  export APPIMAGE_EXTRACT_AND_RUN=1
  PLUGIN_ARGS=""
  if command -v linuxdeploy-plugin-gtk >/dev/null 2>&1 || \
     [ -x "${ROOT}/scripts/linuxdeploy-plugin-gtk.sh" ]; then
    PLUGIN_ARGS="--plugin gtk"
    if [ -x "${ROOT}/scripts/linuxdeploy-plugin-gtk.sh" ]; then
      export PATH="${ROOT}/scripts:${PATH}"
    fi
  fi
  # shellcheck disable=SC2086
  linuxdeploy --appdir "$APPDIR" \
    --executable "${APPDIR}/usr/bin/code-it" \
    --desktop-file "${APPDIR}/usr/share/applications/org.gmgauthier.CodeIt.desktop" \
    --icon-file "${APPDIR}/usr/share/icons/hicolor/scalable/apps/code-it.svg" \
    $PLUGIN_ARGS \
    --output appimage
  mkdir -p "$DISTDIR"
  for f in "${ROOT}/Code-It-${VERSION}"-*.AppImage \
           "${ROOT}/code-it-${VERSION}"-*.AppImage \
           "${ROOT}/build/Code-It-${VERSION}"-*.AppImage \
           "${ROOT}"/*.AppImage; do
    [ -e "$f" ] || continue
    mv -f "$f" "$DISTDIR/"
  done
  echo "appimage: $(ls -1 "$DISTDIR"/*.AppImage 2>/dev/null | tail -1)"
}

case "$JOB" in
  tarball) do_tarball ;;
  deb)     do_deb ;;
  appimage) do_appimage ;;
  all)
    do_tarball
    do_deb
    do_appimage
    ;;
  *)
    echo "Usage: $0 [tarball|deb|appimage|all]" >&2
    exit 2
    ;;
esac
