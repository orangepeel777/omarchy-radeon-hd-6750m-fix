set -eu
target=${1:-"$PWD/private"}
test -e "$target/lib/libEGL_mesa.so.0" 
printf '{"file_format_version":"1.0.0","ICD":{"library_path":"%s/lib/libEGL_mesa.so.0"}}\n' "$target" > "$target/share/glvnd/egl_vendor.d/50_mesa.json"
for sub in gbm dri; do
 if [ ! -e "$target/lib/$sub/libgallium-26.3.1.so" ]; then
  ln -s ../libgallium-26.3.1.so "$target/lib/$sub/libgallium-26.3.1.so"
 fi
done
ldd "$target/lib/gbm/dri_gbm.so" | grep gallium
ldd "$target/lib/libEGL_mesa.so.0" | grep gallium
strings "$target/lib/libgallium-26.3.1.so" |grep -Fx R600_NATIVE_FENCE_FD
