#!/bin/zsh
set -eu
cd "${0:a:h}/.."
python3 tools/profiles.py
studio=/Applications/BambuStudio.app/Contents/MacOS/BambuStudio
root="$PWD"
parts=(Leaf-fit-check Leaf Leaf-elbow)
if [[ "${1:-}" == v3 ]]; then parts=(Leaf-v3-test-39.4 Leaf-v3-straight-39.4); fi
for spec in "${parts[@]}"; do
    target="$root/stand"
    process=process
    if [[ $spec == Leaf-elbow ]]; then target="$target/alternative"; fi
    if [[ $spec == Leaf-v3-* ]]; then target="$target/v3"; fi
    if [[ $spec == Leaf-v3-test-* ]]; then process=check; fi
    if [[ $spec == Leaf-fit-check ]]; then
        target="$target/fit-check"
        process=check
    fi
    echo "Slicing $spec" 
    out="$root/build/stand/$spec-print"
    mkdir -p "$out/check"
    cd "$out"
    "$studio" --datadir "$out/config" --load-settings "$root/build/stand/machine.json;$root/build/stand/$process.json" \
        --load-filaments "$root/build/stand/filament.json" --orient 0 --arrange 1 --ensure-on-bed \
        --slice 0 --export-3mf "$spec-A1-mini.3mf" --outputdir "$out" \
        "$target/$spec.stl" >slice.log 2>&1 || { tail -20 slice.log; exit 1; }
    cd check
    "$studio" --datadir "$out/config" --slice 0 --outputdir "$PWD" "../$spec-A1-mini.3mf" >reslice.log 2>&1 || { tail -20 reslice.log; exit 1; }
    grep -E 'main_used_g|warning_message|total_predication|sparse_infill_density|return_code|support_toolpath_time' result.json
    python3 -c 'import json; result=json.load(open("result.json")); assert result["return_code"]==0 and len(result["sliced_plates"])==1 and not result["sliced_plates"][0]["warning_message"]'
    cp "../$spec-A1-mini.3mf" "$target/"
done
