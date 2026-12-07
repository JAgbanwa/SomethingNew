# v8.3 — integrity maintenance

Scope: error handling and scientific provenance. No new visual effects, navigation modes or mathematical formula changes.

- V8 full audits now verify each saved X/Y against the expected scanned grid and sign-branch insertion order, not merely the total row count. A bounded audit is clearly classified as partial, and legacy datasets are not attributed a fabricated v8 sequence.
- Interrupted-scan resume requires the method identifier from the checkpoint to match the scanner's exact version-8 convention. Different root algorithms must never be combined in one scan database.
- Generic 256-bit multiplication detects high-limb overflow rather than returning a truncated product. Exact cube-root calls beyond the signed-64-bit scan domain reject the input before narrowing from floating point. Normal scanner outputs are unchanged.
- Tests cover row-order swapping with otherwise valid cube equations, resume with altered numerical method, arithmetic boundaries, and normal scan output.
- Added an opt-in repository CI workflow to compile and test the *entire native Windows target* with MSVC, plus the Linux headless tools. This workflow has not run here.

Limit: production Windows compilation and GPU operation still require on-device validation.
