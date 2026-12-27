module load vtune

vtune -collect hotspots \
  -knob sampling-mode=sw \
  -knob sampling-interval=20 \
  -duration 3600 \
  -data-limit=0 \
  -finalization-mode=none \
  -result-dir profiling/run-test \
  -- ./build/src/SortNetSAT