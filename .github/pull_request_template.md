## Summary
<!-- Briefly describe what changed and why. -->

## Testing
<!-- How did you verify this? Attach screenshots for UI changes. -->

## Checklist
- [ ] `ctest --test-dir build --output-on-failure` passes (if C++/QML changed)
- [ ] Version bump (if releasing) uses `scripts/bump-version.sh <x.y.z>`
- [ ] New plasmoids are registered in both `CMakeLists.txt` and `packaging/fedora/keytap.spec` (if applicable)
