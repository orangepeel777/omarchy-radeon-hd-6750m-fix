set -eu
export PATH="$PWD/buildenv/bin:$PATH"
root="$PWD"
prefix="$root/private"
if ! test -d mesa-26.3.1; then tar -xf mesa-26.3.1.tar.xz; patch --batch -d mesa-26.3.1 -p1 <fence.patch; patch --batch -d mesa-26.3.1 -p1 <local.patch; fi
cd mesa-26.3.1
meson setup build --prefix="$prefix" --libdir=lib --buildtype=release -Doptimization=1 -Db_ndebug=true -Dplatforms=wayland,x11 -Dgallium-drivers=r600 -Dvulkan-drivers= -Dllvm=disabled -Dgles1=disabled -Dgles2=enabled -Degl=enabled -Dgbm=enabled -Dglvnd=enabled -Dgallium-va=enabled -Dvideo-codecs=all -Dtools= -Dbuild-tests=false -Dvalgrind=disabled -Dlibunwind=disabled -Dlmsensors=disabled -Dgallium-rusticl=false '-Dc_link_args=-Wl,-rpath,$ORIGIN' '-Dcpp_link_args=-Wl,-rpath,$ORIGIN' >../config.log 2>&1 || { tail -20 ../config.log; exit 1; }
nice -n 12 ninja -C build -j4 >../build.log 2>&1 || { tail -15 ../build.log; exit 1; }
meson install --no-rebuild -C build >../install.log
