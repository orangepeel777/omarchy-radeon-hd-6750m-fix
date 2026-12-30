# Omarchy Radeon HD 6750M fix for Chrome and Chromium flicker

On a 2011 iMac with a Radeon HD 6750M (TURKS, 1002:6741), moving the pointer or scrolling could make parts of Chromium windows flash or show an older frame. In short tests on Hyprland with Wayland, enabling native fences in Mesa’s r600 driver eliminated the backward jumps we measured. Hardware acceleration stayed on.

This experimental reproduction uses [d0d0-the-bird’s native fence patch](https://github.com/d0d0-the-bird/mesa-r600-native-fence/tree/d70f18c2b14fe1bb7e6d30e5a2f276707e41b0aa). Our additions are a switch to compare both paths in one build, a timeout overflow fix, browser launchers and tests. Codex assisted with development and testing.

**Keep this build local to a test process.** It includes only r600. A desktop using Intel graphics or software rendering may fail to start if you replace system Mesa. This build receives no automatic security updates. Leave the kernel driver and system libraries in place.

## Results

| Test | Captures | Unreadable | Backward steps |
|---|---:|---:|---:|
| Stock Mesa | 377 | 11 | 184 |
| Private build, native fences off | 608 | 36 | 205 |
| Private build, native fences on | 660 | 0 | 0 |
| Installed Chromium launcher | 1,007 | 0 | 0 |
| Google Chrome launcher | 243 | 0 | 0 |

The counter advanced with each browser animation frame. The checker sampled a 12-bit code in the test window. A backward step means a lower number followed a higher one among readable samples. Capture rates vary, so these are counts per run, not frame rates. The installed Chromium test lasted 18 seconds. The native probe also passed 1,024 synchronization round trips and pixel checks, with no increase in open file count after warm-up. These measurements cover one machine with Mesa 26.3.1 and browser version 159.0.8154.112. Longer sessions and other cards need independent testing. The counter wraps at 4,096 frames. Keep runs short enough to avoid a wrap.

## Reproduce

The included fence.patch comes from [mesa-r600-native-fence](https://github.com/d0d0-the-bird/mesa-r600-native-fence), MIT license included. local.patch adds a same-build on/off switch and protects the timeout conversion from overflow. The upstream Mesa sources are available from the [official archive](https://archive.mesa3d.org/mesa-26.3.1.tar.xz). See [release checksums](https://docs.mesa3d.org/relnotes/26.3.1.html).

For a clean test build, use an empty working directory containing this bundle. Install Mesa development prerequisites, including GCC, libdrm, libglvnd, glslang, libva, Wayland and X11 headers, bison, flex, Python, YAML, packaging, Meson, Ninja and Mako. The original build used a Python virtual environment called buildenv with system site packages. Use a scale of 1 on Hyprland with grim installed. Check /dev/dri/by-path and set RENDER_NODE to the Radeon render device if it differs from /dev/dri/renderD128. No administrator access is required.

```sh
python -m venv --system-site-packages buildenv
buildenv/bin/pip install meson mako packaging pyyaml
curl -fLO https://archive.mesa3d.org/mesa-26.3.1.tar.xz
echo '4e4e438eac7b840a9383988cbb7c08dad8041da544b9319fc26d319fa7348961  mesa-26.3.1.tar.xz' | sha256sum -c - || exit 1
bash compile.sh && bash prepare.sh || exit 1
gcc -O2 -Wall probe.c -o probe -lEGL -lgbm -lGLESv2
( . ./env-test && timeout 18 ./probe )
PRIVATE="$PWD/private" R600_NATIVE_FENCE_FD=1 python check.py test-on
PRIVATE="$PWD/private" R600_NATIVE_FENCE_FD=0 python check.py test-off
```

The off test may cause visible flicker. Keep the test window unobstructed. The checker reads a narrow screen region with grim and saves timing and counter values. Each run creates a local browser profile and log. Keep these private. For Chrome set EXE=/opt/google/chrome/chrome in the test environment.

## Optional browser launchers on Arch

The examples assume card0 is the tested Radeon and the browser packages match the test versions. Check the package versions before building. After a successful build and tests on matching packages, run these commands from the project directory.

```sh
install -Dm755 launch/chromium private/bin/chromium
install -Dm755 launch/google-chrome-stable private/bin/google-chrome-stable
pacman -Q mesa chromium > private/build-versions
pacman -Q mesa google-chrome > private/chrome-versions
private/bin/chromium --user-data-dir="$PWD/profile-radeon" --ozone-platform=wayland
```

Use the command for the browser you have installed. For Chrome use `private/bin/google-chrome-stable` and a distinct profile. The launchers omit a saved standalone `--disable-gpu` flag and fall back to software rendering on version mismatch. Rebuild and test after package updates before recording new versions.

## Roll back

Close the test profile and use your normal browser launcher. To force software rendering in both example wrappers, run `touch private/use-software` and relaunch. To undo that switch, rename the file. No system configuration changes are needed.
