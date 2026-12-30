#!/usr/bin/env bash
# Opens the portable packages inside another distribution's container, with software graphics.
# Usage: scripts/check-portable.sh IMAGE DIRECTORY_WITH_THE_PACKAGES [SCREENSHOT.png]
# Needs docker, Xvfb and ImageMagick. The container installs only a Vulkan driver, so the
# libraries, fonts and tools have to come from the package. It does not sign in to Discord.
set -euo pipefail
[ $# -ge 2 ] || { echo "usage: $0 IMAGE DIRECTORY [SCREENSHOT.png]" >&2; exit 2; }
image=$1 packages=$(realpath "$2") shot=$(realpath -m "${3:-/tmp/bloodycord-window.png}")
work=$(mktemp -d)
display=:97
container="bloodycord-check-$$"
xvfb=
trap 'docker rm -f "$container" >/dev/null 2>&1 || true; [ -z "$xvfb" ] || kill "$xvfb"; rm -rf "$work"' EXIT
Xvfb "$display" -screen 0 1280x800x24 -ac -nolisten tcp >/dev/null 2>&1 & xvfb=$!

cat > "$work/inside.sh" <<'I'
set -eu
. /etc/os-release
echo "system: $PRETTY_NAME"
case "$ID" in
    fedora) dnf install -y mesa-vulkan-drivers ;;
    arch) pacman -Syu --noconfirm vulkan-swrast ;;
    opensuse*) zypper -n install libvulkan_lvp ;;
    debian|ubuntu) apt-get update && apt-get install -y --no-install-recommends mesa-vulkan-drivers ;;
    *) echo "unknown system" >&2; exit 1 ;;
esac > /tmp/install.log 2>&1 || { tail -5 /tmp/install.log; exit 1; }
getconf GNU_LIBC_VERSION
export HOME=/tmp/home; mkdir -p "$HOME" /tmp/app
tar -xzf /packages/bloodycord-*.tar.gz -C /tmp/app --strip-components=1
cp /packages/bloodycord-*.AppImage /tmp/bloodycord.AppImage; chmod +x /tmp/bloodycord.AppImage
missing=$(LD_LIBRARY_PATH=/tmp/app/lib:/tmp/app/lib/shared ldd /tmp/app/bin/bloodycord /tmp/app/libexec/* /tmp/app/lib/*.so* 2>/dev/null | grep 'not found' || true)
[ -z "$missing" ] || { echo "missing libraries: $missing"; exit 1; }
/tmp/bloodycord.AppImage --appimage-extract-and-run --headless-render /tmp/appimage.png --frames 2
[ -s /tmp/appimage.png ]; echo "AppImage: drew the interface"
# There is no keyring here. Reaching the point where it looks for D-Bus shows that it loads.
answer=$(/tmp/app/tools/secret-tool lookup bloodycord check 2>&1 || true)
echo "$answer" | grep -qiE 'd-?bus' || { echo "secret-tool did not start: $answer"; exit 1; }
echo "secret-tool: starts"
touch /tmp/opening
exec /tmp/app/bloodycord
I
docker pull -q "$image" >/dev/null
docker run -d --name "$container" -e DISPLAY="$display" -v /tmp/.X11-unix:/tmp/.X11-unix \
    -v "$packages:/packages:ro" -v "$work/inside.sh:/inside.sh:ro" --entrypoint bash "$image" /inside.sh >/dev/null
running() { [ "$(docker inspect -f '{{.State.Running}}' "$container")" = true ]; }
colors=0
for _ in $(seq 150); do
    running || break
    if docker exec "$container" test -e /tmp/opening 2>/dev/null; then
        sleep 5
        running || break
        DISPLAY=$display import -window root "$shot"
        colors=$(identify -format %k "$shot")
        [ "$colors" -lt 50 ] || break
    fi
    sleep 2
done
docker logs "$container" 2>&1 | tail -12
running || { echo "the program closed" >&2; exit 1; }
[ "$colors" -ge 50 ] || { echo "the window is empty ($colors colors)" >&2; exit 1; }
echo "window: open, $colors colors"
