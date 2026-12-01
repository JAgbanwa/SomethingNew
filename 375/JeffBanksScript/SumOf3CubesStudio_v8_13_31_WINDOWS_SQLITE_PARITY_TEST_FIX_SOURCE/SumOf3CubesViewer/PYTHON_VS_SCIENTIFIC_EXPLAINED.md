# Pottus — Your Original Python Viewer vs. SumOf3Cubes Studio

**This note is for you.** It explains what we kept from your original 3D plot, what we changed, which problems we found, and what we still cannot guarantee. I have kept the explanations simple so that the differences are easy to check without reading all the C++.

**Version compared:** Studio **v8.13.31** against your original `3dlatticeplot_3.py`.
**Status:** Your latest Windows log confirms that **the native program and all test programs built successfully in v8.13.30**. However, a Python comparison test failed when Windows refused to remove a temporary database file that our test code had left open. We fixed that test code in **v8.13.31**; Windows must still rerun the tests. The 3D window and F2 switch also still need checking on Windows. Please do not treat this as a finished, defect-free release yet.

## 1. Your original Python is kept unchanged

Your Python code is preserved at `legacy/3dlatticeplot_3.py`. We have **not edited that file**. Its SHA-256 fingerprint is:

`201a243dae1459bb8d70222787eed2bec2e1b67f05df08b63ba7dc6e129abfd9`

Think of that fingerprint like a seal: if the file's contents change, its fingerprint changes. It lets us check that the original reference remains intact.

**There are two conversion modes inside the same native Windows viewer**, `sumof3cubes.exe`:

- **Conversion → Legacy Original (Python)**: a **C++ copy of your Python data-to-dots calculations**. It deliberately keeps the original rounding, dot positions, colour rules, and limits so we have a fair starting point.
- **Conversion → Scientific**: our updated way of reading, checking, and drawing the numbers. It tries to avoid mistakes caused by rounding and bad database records.

**F2** changes between them, using the same database. Both modes use the Studio OpenGL window; the legacy mode does **not** run your original PyQtGraph drawing code inside that window. The original script can still be run separately as a reference. The C++ conversion has been compared with the original Python functions in automated tests, but no one has proved that their windows look pixel-for-pixel identical.

**One naming trap:** Studio also has a *scanner* option called **Legacy Original**. That is a separate switch for the supplied **C++ Z-calculation loop**. Your Python script **does not search for X and Y, calculate Z, or generate solutions**. It reads an existing SQLite database and draws it. We have kept those two ideas separate.

## 2. What the numbers mean

Every row is meant to describe four whole numbers:

`K = X³ + Y³ + Z³`.

For the **current scanner**, we start with two positive sizes, `x` and `y`, where `x > y`, and keep only pairs that satisfy `x³ < 2 × y³`. We test the two sign arrangements separately:

- `(+x, −y, negative Z)`, usually called `+--`.
- `(−x, +y, positive Z)`, usually called `-++`.

For each arrangement, the scanner chooses the **smallest whole-number Z** that makes `K` zero or greater. In other words, the next smaller Z would make K negative. We test that using exact whole-number arithmetic, not a rounded cube root.

**Important:** K is zero or positive in *both* branches under this scanner rule. The lower half of the 3D diagram is a **mirror used for viewing**. A dot below the middle plane does **not** mean its true K is negative.

For example, `X = -11`, `Y = 10`, `Z = 7` gives `K = 12` and uses the smallest allowed Z. Changing Z to 8 gives `K = 181`; the cube equation still works, but it is **not** the Z chosen by this scanner. The Scientific mode can catch this mistake in databases marked as current scans.

## 3. What can go wrong in your Python picture?

These are limitations of using your script as a **scientific measuring tool**. They are **not a criticism of your original scanning algorithm**, because the script does not contain that algorithm. Some are deliberate drawing choices; others can make points look misleading.

| In your Python viewer | What you might see | What we do in Scientific mode |
| --- | --- | --- |
| **The XY ratio is stored as a decimal-like `REAL` number.** Computers round it when it gets extremely precise. | Two different ratios can become the **same value**, making separate dots appear in one stripe. | Work out the ratio from the original X and Y whole numbers using GMP, then convert only the final drawing position. |
| **`ORDER BY ABS(X)` asks SQLite to sort numbers stored as text.** At very large sizes, SQLite may round them while sorting. | A bigger X might appear before a smaller X, or two different X values might be treated as tied. | Sort the full decimal X values without first turning them into rounded numbers. |
| **`Y ASC` sorts text like words.** | Positive `10` can come before `9`. If we stop after a set number of rows, we can pick the wrong dots. | Sort signed Y as an actual whole number **before** limiting the rows. |
| **The Python branch check looks at the signs of X and Y, not Z.** | A row with the wrong sign for Z can still get a `+--` or `-++` label. | Check all three signs. For current scans, check the Z rule as well. |
| **Python trusts the stored K and Z.** | It may draw a point whose cube equation is wrong, or whose Z is not the scanner's chosen Z. | Check `X³+Y³+Z³=K`. For recognised current scans, also check the smallest-Z rule, ratio limit and stored helper values. |
| **Unreadable rows are silently skipped (`except Exception: pass`).** | A plot with missing points can look complete. | Stop verified scientific loading with an explanation instead of hiding a damaged row. |
| **Blue/red colour mostly follows the size of `|Z|`.** | Two dots with a similar colour do **not** necessarily have a similar XY ratio. | Use a colour scale tied to local XY ratio and distinguish the two sign branches. This is a new visual choice, not a correction to your equation. |
| **One branch is drawn at `−K`.** | Someone may mistake the bottom half for negative *actual* K values. | Label the mirror as *branch-separated display height*. We also offer a *true-K* view. |
| **Very large K values are clipped at about the 99th percentile.** | Two different large K values can be drawn at the same top or bottom height. | Still allow a bounded picture, but calculate the cutoff with exact arithmetic and explain that the height is a display scale. |
| **A point limit and filters choose which records are drawn.** | The number of dots on screen is not the total number of solutions found by a scan. | Report the source count separately from the displayed count; label previews as samples. |

**A real example of rounding:** For very large X and nearly equal Y values, two mathematically different XY ratios can both round to `−1.0` in Python. Your original converter then puts them in the **same horizontal position**. The Scientific converter can keep the ratios separate using the original integers. This was reproduced in earlier code audits; it is not just a guess.

**A detail about the red dots:** Your code makes a dot bright red when the **original signed K** is `< 1000`. Studio's Scientific highlight uses the exact **size of K** (strict `|K| < 1000`). They agree for the current nonnegative-K scanner, but can differ for old databases containing negative K. The different colouring is intentional and should be labelled.

**A detail about `EXCLUDE_ABOVE_MAX_K_PERCENT = 1.00`:** In the Python code, `1.00` means **100% of the largest |K|**. It does *not* mean “within 1% of the middle plane.” The Scientific near-plane percentage is a different control.

## 4. What we added to Studio

The Scientific branch now has **whole-number checks**, so it can catch a K value that does not match its cubes. It also checks the scanner's minimum-Z rule when the database says it was generated by a supported current scan.

We added **exact XY ratios**, correct numeric ordering, a visible **K=0 reference plane**, and an option to show **real K** instead of only mirrored heights. We also added ways to inspect nearby K values, density by slice, and observed links between neighbouring slices.

These displays can help you notice patterns. They are **not new mathematical proofs**. A coloured band may come from the choice of scale, sampling, or camera angle. A link between two dots is an **observed link in the loaded rows**, not a proven formula that predicts every next dot.

The screen still draws with floating-point coordinates, so it cannot place every possible huge number perfectly. We now detect some cases where different X slices would collapse onto the same drawing layer and refuse to show a misleading picture.

## 5. Our own mistakes — not problems with your Python

We also had bugs while building Studio. We want to be clear about that:

- We previously had incorrect sign handling or root choices in development. Both signs must calculate Z **independently**, and a correct cube sum alone does not prove Z is minimal.
- Early Studio code used the wrong sort order for Y and mixed local/global plot ranges. We added tests and corrected those paths.
- Some early versions let malformed rows disappear or accepted a recalculated but incorrect Z. We strengthened checks and added corruption tests.
- Several versions treated damaged database metadata as an old import and skipped current-scan checks. Those bypasses were reproduced and corrected.
- The first C++ copy of the Python conversion accidentally rounded stored XY ratios **more than Python did**. We fixed that *copying mistake*; the unchanged original remains the baseline.
- We introduced Windows build and packaging problems. These are **Studio problems**, not Python problems.

We are keeping the **original Python file unchanged** precisely so we can see the differences instead of rewriting history.

## 6. Why different scan totals do not automatically mean a bug

The exact scanner has been checked independently on two different **starting points**, both with a 1,000-by-1,000 grid:

| Start at X, Y | Branch rows produced | What this means |
| --- | ---: | --- |
| `(1, 1)` | **205,508** | Tests X and Y values starting at 1. |
| `(1000, 1000)` | **564,124** | Tests a completely different range starting at 1000. |

Both counts include **both sign branches**. More dots from the second scan do **not** mean the first scan counted incorrectly.

The example `data/examine.db` contains **205,160** historical rows, including **64** that do not satisfy the current strict ratio rule. It is **not** the same as a complete current `(1,1)` scan. So we should not compare those two counts as though the scans had identical settings.

To settle a disputed count in your own database, we need to run the independent `sum3_audit` tool on **that exact database**. A screenshot or a similar-looking count does not establish its scan history.

## 7. What your Windows test logs show now

First, you reported two **real compilation problems** in earlier Studio versions: a missing `gmpxx.h` include path and an unclear multiplication type in the GMP code. Those were **our C++ build mistakes**, not problems with your Python viewer. We fixed them in v8.13.30.

**Your latest v8.13.30 log shows the compiler got past both problems.** It built the native viewer and all test programs. Then it ran 28 tests: **27 passed and one failed**. This is progress, but it is **not** a full Windows pass.

The remaining problem was in **our Python-versus-C++ comparison test**, not in your original Python script and not in the sum-of-three-cubes mathematics. The comparison made a small temporary SQLite file called `reference.db`. Our test used Python's `with sqlite3.connect(...)`, which finishes a database transaction but **does not close the file**. Windows correctly refused to delete it while it was still open (`WinError 32`), and the test stopped during cleanup.

**v8.13.31 correction:** We now **close** both database connections explicitly before cleanup. We added a separate test that keeps the connections from being automatically cleaned up and checks that `close()` was called. That test **failed with the old code and passed after the fix** on Linux. The original Python comparison calculations were **not changed**, and the source file `legacy/3dlatticeplot_3.py` is still byte-for-byte intact.

**What we know:** The v8.13.30 source compiled under your MSVC toolchain and the first 27 Windows tests passed. The v8.13.31 test-cleanup code passes on Linux. **What we do not know yet:** Whether the full new suite passes on Windows, or whether both conversion modes look and behave correctly in the Windows OpenGL window. These still require a Windows rerun.

## 8. How I suggest you judge the comparison

Use **one copy of the same database** in both conversion modes, with the same sensible point limit. Avoid comparing a *scientific sample* against a *different legacy first-N selection* and calling their dot counts a result. Switch with **F2** and compare the actual X/Y/Z/K values, horizontal positions, colour legends, and the K=0 reference. If the pictures differ, first check whether the change comes from rounding, sorting, clipping, colours, or the chosen K display height.

The original Python script is still available to run on its own if you want to check the native Legacy Original copy. It uses PyQtGraph; Studio uses OpenGL, so camera, point size and exact pixels can still differ even when the point calculations agree.

**Where things stand:** The scanner's tested mathematical rules are much better protected than they were at the start. The Scientific drawing can avoid several real precision and data-checking problems in the Python viewer. But it is still software under test. **A successful Windows build, inspection of both in-app branches, and an audit of your actual database are still required before I would ask you to trust it for publication.**

*Files to check: `legacy/3dlatticeplot_3.py` (unchanged Python); `src/legacy_python_conversion.cpp` (native baseline converter); `src/data.cpp` (scientific loader); `src/scanner_core.cpp` (GMP scanner); `src/exact_k_scale.hpp` (exact K thresholds); `AUDIT_V81330.md` and `AUDIT_V81331.md` (test evidence).*
