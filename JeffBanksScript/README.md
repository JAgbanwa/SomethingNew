# SumOf3Cubes Studio v8.13.31

**Current release:** Scientific GMP method (default) and immutable Legacy Original
Python conversion are two user-selectable branches of the **same native viewer**
(**Conversion** menu or **F2**). The original Python source remains unchanged.
Use the Scientific branch for mathematical interpretation; the Legacy Original
branch intentionally demonstrates the original floating-point/SQL limitations.
See `START_HERE.md` and `LEGACY_ORIGINAL.md` for exact scope and verification.

## GMP scientific scanner and Windows viewer

A C++20 scientific tool for scanning and exploring signed integer observations
of `X³ + Y³ + Z³ = K`. Its scanner uses mandatory GMP/GMPXX; the Windows GUI
uses native Win32/WGL/OpenGL and SQLite. The full source is supplied here.

**Start with `START_HERE.md`.** It covers the current build, scanner formula,
exact ratio gate, the distinction between true K and artificial branch
separation, known scan counts, and database integrity checks.

On Windows, run `BUILD_WINDOWS.cmd` then `RUN_WINDOWS.cmd`. The original CMake →
MSBuild → CTest build flow and project-local GMP bootstrap are preserved. No
vcpkg, virtual-drive mapping or project-managed AppData installation is used.
Existing compatible GMP/GMPXX libraries are reused before any download.

On Linux, use CMake to compile the headless scanner, audit and analysis tools;
`ctest` exercises source mathematics and numerical display transformations.
`AUDIT_V81321.md` records which tests were actually run and which Windows
OpenGL behavior remains unverified.

## Scientific rules

Use Scan → Z method to choose **exact GMP ceiling** (default) or **Legacy Original** (Pottus's
C++ truncation/increment loop with exact GMP root seed); results are
mathematically identical. Batch syntax: `--root-method legacy-original` (`pottus-loop` is a compatibility alias). The
optional independent Python database validator now checks the actual ceiling
rule rather than incorrectly applying the older nearest-root convention.

The supplied `CalculateZTest()` method selects the **least integer Z** with
`X³+Y³+Z³ >= 0`, not a nearest-root approximation. The strict ratio domain is
`|Y| < |X|` and `|X|³ < 2|Y|³`. The two sign branches are calculated
independently. Integer coordinates and K are exact; GPU positions and colours
are visualization approximations. The retained `XYRatio REAL` column is
**not** an exact rational value at high magnitudes.

The viewer defaults to a clearly labelled *branch-separated diagram* using
`sign(X)*|K|`, which is not true signed K. In *true K* mode, both current-method
branches have nonnegative K. Preview is intentionally biased and must not be
used to infer complete source populations or global number-theoretic claims.

## Files

- `PYTHON_VS_SCIENTIFIC_EXPLAINED.md` — direct explanation to Pottus of both in-app conversion modes, limitations, fixes and release status.
- `LEGACY_ORIGINAL.md` — C++ scanner method versus original Python viewer; reference-byte checksum.
- `RUN_LEGACY_ORIGINAL_PYTHON.cmd` — optional launch of the original Python viewer (not a scanner).

- `POTTUS_Z_METHOD.md` — authoritative cube-root-selection method.
- `SCIENCE_METHODS.md` — scientific definitions, independent audit and caveats.
- `AUDIT_V81316.md` — current corrections, verification and remaining limits.
- `data/examine.db` — historical example, not a current-method complete scan.
- `sum3_audit` / `sum3_audit.exe` — read-only, full-record verification tool.
- `BUILD_WINDOWS.cmd`, `CLEAN_WINDOWS.cmd` — project-local Windows build and cleanup.

The existing `USER_MANUAL.pdf` includes earlier math descriptions; defer to
`POTTUS_Z_METHOD.md` and `START_HERE.md` for current numerical definitions.


**Note for Pottus:** Read `PYTHON_VS_SCIENTIFIC_EXPLAINED.md` in the project
root. It directly explains the unmodified Python baseline, the two in-app
conversion modes, the scientific changes, our own mistakes, and the reported
Windows build/test history. The v8.13.30 Windows/MSVC compiler errors are
resolved in the supplied Windows build log, but one Python/SQLite parity test
failed because the **test harness** kept its temporary database open. That
lifetime error is corrected and regression-tested in v8.13.31; its rerun on
Windows is still required.

---

## macOS Terminal guide: build, inspect, scan, and explore

This walkthrough adds a Mac Terminal workflow to the release notes above. It
uses the existing non-Windows CMake build and requires no changes to the C++ or
Python source. Keep the original archive as your reference copy; generated
programs go in `build-macos`, and new reports and scans go in `results`.

The modern scanner window and modern 3D viewer use Win32/WGL and are
Windows-only. On macOS, the native command-line tools can analyze the supplied
database, inspect exact coordinates, create new scans, audit their arithmetic,
export slice statistics, and generate an HTML report. An optional original
Python 3D viewer is described at the end of this guide.

| Tool | What to use it for |
| --- | --- |
| `sumof3cubes --analyze` | Print a dataset summary without opening graphics. |
| `sumof3cubes --inspect-index N` | Inspect an observation in the loaded selection. |
| `sum3_scan_batch` | Create a new scan database. |
| `sum3_audit` | Check stored observations using exact arithmetic. |
| `sum3_slice_stats` | Export a complete source census by slice and sign branch. |
| `sum3_report` | Create a standalone HTML report to open in a browser. |
| `sqlite3 -readonly` | Query the stored records directly from Terminal. |

**How to follow the guide:** paste one command block at a time, press Return,
and wait for it to finish. If a command fails, resolve that error before moving
on. Keep the same Terminal window open from dependency setup through the build:
the commands set a few variables that later commands reuse. Run the application
commands from the project directory containing `CMakeLists.txt` and `data`.

**Verification scope:** the commands were checked against this v8.13.31 source,
and the SQL examples were checked read-only against the bundled database. This
guide does not claim that a macOS build or graphical session has been tested.
The first build below disables developer tests; a successful build is not a
claim that the CTest suite passed.

### 1. Check your Mac and install the developer tools

Open **Terminal** from Applications > Utilities, or find it with Command-Space.

```bash
uname -m
sw_vers -productVersion
```

`arm64` normally means Apple Silicon; `x86_64` normally means Intel. On an
Apple Silicon Mac, a Terminal running through Rosetta can also report
`x86_64`. Use a native Terminal session and dependencies for the same
architecture.

Install Apple's command-line developer tools:

```bash
xcode-select --install
```

Finish the installation dialog before continuing. If the tools are already
installed, continue with:

```bash
clang++ --version
```

The project requires a C++20-capable compiler and CMake 3.21 or newer. Use the
latest compatible Command Line Tools for your macOS release. Availability of
a package manager on an old Mac does not by itself guarantee that the old
Apple compiler supports this project. See Apple's
[Command Line Tools instructions](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools).

### 2. Install CMake, GMP, and SQLite

Choose **one** package-manager route. As of December 2026, Homebrew's supported
Mac configuration is Apple Silicon with macOS 15 or later; Intel and older
macOS configurations have reduced support. MacPorts is an alternative for
those systems. See the current
[Homebrew requirements](https://docs.brew.sh/Installation) and
[support tiers](https://docs.brew.sh/Support-Tiers).

#### Route A: Homebrew

If `brew --version` already works, skip the Homebrew installation command.
Otherwise, use the installer published at [brew.sh](https://brew.sh/):

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

Follow the installer's printed **Next steps** to make `brew` available in
Terminal. Then install the dependencies and record their locations:

```bash
brew install cmake gmp sqlite

SUM3_CMAKE="$(brew --prefix cmake)/bin/cmake"
SUM3_GMP_PREFIX="$(brew --prefix gmp)"
SUM3_SQLITE_PREFIX="$(brew --prefix sqlite)"
SUM3_SQLITE="$SUM3_SQLITE_PREFIX/bin/sqlite3"
```

The package pages are [CMake](https://formulae.brew.sh/formula/cmake),
[GMP](https://formulae.brew.sh/formula/gmp), and
[SQLite](https://formulae.brew.sh/formula/sqlite). Using SQLite's explicit
path also works when Homebrew keeps it separate from the macOS-provided copy.

#### Route B: MacPorts

Install the `.pkg` matching your macOS version from the
[official MacPorts installation page](https://www.macports.org/install.php).
Close and reopen Terminal after installation so its path settings take effect.
Then run:

```bash
sudo port selfupdate
sudo port install cmake gmp sqlite3

SUM3_CMAKE=/opt/local/bin/cmake
SUM3_GMP_PREFIX=/opt/local
SUM3_SQLITE_PREFIX=/opt/local
SUM3_SQLITE=/opt/local/bin/sqlite3
```

If prompted, enter your Mac login password; Terminal does not display its
characters. These paths assume MacPorts' standard `/opt/local` installation.
Its packages are [cmake](https://ports.macports.org/port/cmake/),
[gmp](https://ports.macports.org/port/gmp/), and
[sqlite3](https://ports.macports.org/port/sqlite3/).

#### Check the selected tools

After either route, run:

```bash
"$SUM3_CMAKE" --version
"$SUM3_SQLITE" --version
ls "$SUM3_GMP_PREFIX/include/gmp.h" \
   "$SUM3_GMP_PREFIX/include/gmpxx.h" \
   "$SUM3_GMP_PREFIX/lib/libgmp.dylib" \
   "$SUM3_GMP_PREFIX/lib/libgmpxx.dylib"
```

Both version commands should work and all four GMP paths should exist.

### 3. Download the project and enter the correct directory

For a new download:

```bash
mkdir -p "$HOME/Projects"
cd "$HOME/Projects"

git clone --depth 1 --branch main \
  https://github.com/JAgbanwa/SomethingNew.git \
  SumOf3Cubes-Mac
```

If `SumOf3Cubes-Mac` already contains your clone, skip the clone command. Enter
the project directory:

```bash
cd "$HOME/Projects/SumOf3Cubes-Mac/375/JeffBanksScript/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer"

pwd
ls CMakeLists.txt data/examine.db
```

Both filenames should appear. If you already extracted the archive elsewhere,
you can instead `cd` to its `SumOf3CubesViewer` directory and run the same check.
All remaining native-tool commands assume this working directory. There is no
need to `cd` into `build-macos`.

### 4. Build the native Mac tools

```bash
"$SUM3_CMAKE" -S . -B build-macos \
  -G "Unix Makefiles" \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF \
  "-DCMAKE_PREFIX_PATH=$SUM3_GMP_PREFIX;$SUM3_SQLITE_PREFIX" \
  "-DGMP_INCLUDE_DIR=$SUM3_GMP_PREFIX/include" \
  "-DGMP_LIBRARY=$SUM3_GMP_PREFIX/lib/libgmp.dylib" \
  "-DGMPXX_LIBRARY=$SUM3_GMP_PREFIX/lib/libgmpxx.dylib"

"$SUM3_CMAKE" --build build-macos --parallel 4
```

The explicit generator keeps the executables directly in `build-macos`, as
the examples below expect. The dependency paths select native Mac libraries;
the bundled Windows `.lib` files and `build-win32` cache are not Mac build
inputs. Keep the quotes around the semicolon-separated
[`CMAKE_PREFIX_PATH`](https://cmake.org/cmake/help/latest/variable/CMAKE_PREFIX_PATH.html).

This configuration message is expected:

```text
Non-Windows: scientific data/analysis CLI only
```

Check that the program starts:

```bash
./build-macos/sumof3cubes --help
```

### 5. Inspect the supplied results in Terminal

Analyze the full bundled database:

```bash
./build-macos/sumof3cubes \
  --db data/examine.db \
  --analyze
```

The JSON summary should include `loadedRows` of **205160**, `skippedRows` of
**0**, and `uniqueAbsXSlices` of **995**. These sample counts are also checked
by [the repository's database test](tests/test_real_database.cpp).

Keep `--analyze` when you want a summary on macOS. Without `--analyze` or
`--inspect-index`, the program proceeds toward graphics and then reports that
the graphics viewer is Windows-only.

Inspect one observation, including its exact source coordinates:

```bash
./build-macos/sumof3cubes \
  --db data/examine.db \
  --inspect-index 0
```

This prints the summary and then `Point #0`. Change `0` to another valid index
to inspect a different loaded observation. The index is zero-based within the
loaded selection; it is **not the SQLite `rowid`**. The correct option name is
`--inspect-index`, not `--inspect`.

For a large database, `--sample-stride 8 --analyze` can make a preview, but a
sampled or capped selection must not be interpreted as a complete population
count. Use the complete source census in step 8 for whole-source statistics.

### 6. Query the stored observations directly

The following commands open SQLite **read-only** and return to your normal
Terminal prompt when finished. SQLite's own
[command-line documentation](https://www.sqlite.org/cli.html) explains its
output options and interactive shell.

Show the table definition:

```bash
"$SUM3_SQLITE" -readonly data/examine.db '.schema scannedrange'
```

Count the observations and distinct stored K values:

```bash
"$SUM3_SQLITE" -readonly -header -column data/examine.db \
  'SELECT COUNT(*) AS observations,
          COUNT(DISTINCT K) AS distinct_k
   FROM scannedrange;'
```

For the supplied database, the result is **205160 observations** and
**141448 distinct K values**.

Display the first five stored rows:

```bash
"$SUM3_SQLITE" -readonly -header -column data/examine.db \
  'SELECT rowid, X, Y, Z, K, KPM, XYRatio
   FROM scannedrange
   ORDER BY rowid
   LIMIT 5;'
```

Look specifically for stored observations with **K = 375**:

```bash
"$SUM3_SQLITE" -readonly -header -column data/examine.db \
  "SELECT rowid, X, Y, Z, K, KPM, XYRatio
   FROM scannedrange
   WHERE K='375'
   ORDER BY rowid;"
```

The supplied database contains this row:

```text
rowid  X    Y   Z   K    KPM  XYRatio
104    -25  20  20  375  -5   -1.25
```

It satisfies `(-25)^3 + 20^3 + 20^3 = 375`. The coordinates have greatest
common divisor 5, so this is a **non-primitive stored example**. A match, or
the absence of a match, describes the database you queried; it does not
establish a complete search of all integer solutions.

The integer fields `X`, `Y`, `Z`, `K`, and `KPM` are stored as decimal **TEXT**
so large integers retain all their digits. `XYRatio` is stored as **REAL**.
Use quoted exact matches such as `K='375'`. For arbitrary large coordinates,
SQLite casts or arithmetic can overflow or lose precision; use `sum3_audit`
for exact arithmetic checks.

For the project's canonical decimal strings, inspect the ten smallest
nonnegative stored K values without converting them to floating point:

```bash
"$SUM3_SQLITE" -readonly -header -column data/examine.db \
  "SELECT X, Y, Z, K
   FROM scannedrange
   WHERE K NOT LIKE '-%'
   ORDER BY length(K), K COLLATE BINARY, rowid
   LIMIT 10;"
```

Length followed by lexical ordering gives numeric order for nonnegative
decimal strings without leading zeros. This assumption is appropriate for
the supplied database and the scanner's canonical output; it is not a general
sort for arbitrary text imported from elsewhere.

### 7. Create a results folder and open a browser report

Create a separate folder for this exploration session:

```bash
SUM3_OUT="results/session-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$SUM3_OUT"
printf 'Results folder: %s\n' "$SUM3_OUT"
```

Generate a report for the bundled database:

```bash
./build-macos/sum3_report \
  --db data/examine.db \
  --output "$SUM3_OUT/sample-report.html"

open "$SUM3_OUT/sample-report.html"
```

The report opens in your default browser. It contains charts, a heatmap,
inspection details, and a filterable table of up to 30 listed observations,
and works offline. The table filter searches those listed observations; use
the SQLite queries to search the whole database. This is the browser report;
it does not open the Windows 3D application.

The exporters and scanner refuse existing output filenames. For a repeat,
create another session folder with the block above, or choose another output
name. If you reuse the same session, change `sample-report.html` to something
like `sample-report-2.html`.

### 8. Export complete slice statistics and audit the database

Create a CSV census covering the source records, rather than a sampled view:

```bash
./build-macos/sum3_slice_stats \
  --db data/examine.db \
  --output "$SUM3_OUT/sample-slices.csv"

head -n 6 "$SUM3_OUT/sample-slices.csv"
```

The CSV includes observation counts, exact minimum observed absolute K, and
witness coordinates by absolute-X slice and sign branch. It is a census, not
an arithmetic correctness audit. To check the arithmetic separately:

```bash
./build-macos/sum3_audit \
  --db data/examine.db \
  --report "$SUM3_OUT/sample-audit.txt"
```

Read the audit's categories carefully. The supplied database is historical
and includes 64 observations outside the current strict ratio domain, as
documented in [START_HERE.md](START_HERE.md). It must not be treated as a
complete scan made with the current method, or resumed as one.

If you import the CSV into a spreadsheet, import the exact integer columns as
**Text** to retain their digits. Some CSV fields are quoted and contain commas;
use a CSV-aware reader rather than splitting lines at every comma.

### 9. Run a small new scan, then explore its results

Start with this finite scan:

```bash
./build-macos/sum3_scan_batch \
  --x 1 \
  --y 1 \
  --x-steps 100 \
  --y-steps 100 \
  --output "$SUM3_OUT/mac-scan.db"
```

This tests magnitudes 1 through 100 on each axis. The scanner considers two
signed branches for every pair, and stores the pairs that pass its exact
ratio gate. The expected final result includes:

```text
RESULT status=completed branchChecks=20000 stored=1984
```

The actual line also includes the output database path. The expected count
comes from the source's exact filter; it is not a claim that this example was
executed on a Mac during preparation of this guide.

Audit and analyze the new file:

```bash
./build-macos/sum3_audit --db "$SUM3_OUT/mac-scan.db"

./build-macos/sumof3cubes \
  --db "$SUM3_OUT/mac-scan.db" \
  --analyze
```

Create its report:

```bash
./build-macos/sum3_report \
  --db "$SUM3_OUT/mac-scan.db" \
  --output "$SUM3_OUT/mac-scan.html"

open "$SUM3_OUT/mac-scan.html"
```

Search the new database from Terminal as well:

```bash
"$SUM3_SQLITE" -readonly -header -column "$SUM3_OUT/mac-scan.db" \
  "SELECT X, Y, Z, K
   FROM scannedrange
   WHERE K='375'
   ORDER BY rowid;"
```

`--x` and `--y` are starting magnitudes. `--x-steps` and `--y-steps` are
counts, not final coordinates. Changing the dimensions changes how much work
is done. This scanner does not accept a target-K option; filter the produced
observations afterward. Increase the dimensions only after the small example
works, and give every new scan its own output filename.

### 10. Return to the project in a later Terminal session

The installation and build steps are normally one-time setup. On another day,
open Terminal and enter the same project directory:

```bash
cd "$HOME/Projects/SumOf3Cubes-Mac/375/JeffBanksScript/SumOf3CubesStudio_v8_13_31_WINDOWS_SQLITE_PARITY_TEST_FIX_SOURCE/SumOf3CubesViewer"

./build-macos/sumof3cubes --db data/examine.db --analyze
```

If you downloaded it elsewhere, substitute your own project directory.
Terminal variables do not persist into a new session. Before using the SQLite
examples, set its path again with the one command for your package manager:

```bash
# Homebrew:
SUM3_SQLITE="$(brew --prefix sqlite)/bin/sqlite3"
```

```bash
# MacPorts:
SUM3_SQLITE=/opt/local/bin/sqlite3
```

For new reports or scans, repeat the session-folder block from step 7. To
reopen an existing report, find it under the project's `results` directory;
there is no need to regenerate it. This opens that folder in Finder:

```bash
open results
```

### Optional: launch the original Python 3D viewer from Terminal

The file [legacy/3dlatticeplot_3.py](legacy/3dlatticeplot_3.py) can be tried as
a native Mac viewer for the supplied database. It is a historical visualizer,
not the scanner or the modern Windows interface. Its float/SQL conversion
limitations are preserved; use the scientific CLI and audit for numerical
claims. See [LEGACY_ORIGINAL.md](LEGACY_ORIGINAL.md).

This proposed environment uses Python 3.12. The selected PyQt5 release has
native Mac packages for both Apple Silicon and Intel on macOS 11 or later.
The following is based on source and package compatibility; rendering still
needs to be checked on your Mac.

Install Python using the package manager you chose earlier:

```bash
# Homebrew:
brew install python@3.12
SUM3_PYTHON="$(brew --prefix)/bin/python3.12"
```

```bash
# MacPorts alternative:
sudo port install python312
SUM3_PYTHON=/opt/local/bin/python3.12
```

Then create an isolated environment and install these versions:

```bash
"$SUM3_PYTHON" -m venv "$HOME/.venvs/sum3-legacy"

"$HOME/.venvs/sum3-legacy/bin/python" -m pip install --upgrade pip

"$HOME/.venvs/sum3-legacy/bin/python" -m pip install \
  "numpy==2.3.5" \
  "PyQt5==5.15.11" \
  "pyqtgraph==0.14.0" \
  "PyOpenGL==3.1.10"
```

`pyqtgraph==0.14.0` matters: its `projectionMatrix(region, viewport)` matches
the unchanged script's point-selection code. The script imports PyQt5
directly, so the launch command explicitly selects that Qt binding.

From the project directory, launch:

```bash
(
  cd data || exit 1
  PYQTGRAPH_QT_LIB=PyQt5 \
    "$HOME/.venvs/sum3-legacy/bin/python" \
    ../legacy/3dlatticeplot_3.py
)
```

The `cd data` step is required because the original script looks for
`examine.db` in its current directory. The parentheses return you to the
project directory after the viewer closes. Keep Terminal open while it runs.
Left-drag rotates, W/S zoom, Up/Down move forward/backward, R resets the
camera, and right-click inspects a nearby point.

Dependency references: [Python venv](https://docs.python.org/3.12/library/venv.html),
[PyQt5 5.15.11](https://pypi.org/project/PyQt5/5.15.11/),
[NumPy 2.3.5](https://pypi.org/project/numpy/2.3.5/),
[pyqtgraph 0.14.0](https://pypi.org/project/pyqtgraph/0.14.0/),
[its GLViewWidget API](https://pyqtgraph.readthedocs.io/en/pyqtgraph-0.14.0/_modules/pyqtgraph/opengl/GLViewWidget.html),
[its Qt selection](https://pyqtgraph.readthedocs.io/en/pyqtgraph-0.14.0/_modules/pyqtgraph/Qt.html),
and [PyOpenGL 3.1.10](https://pypi.org/project/PyOpenGL/3.1.10/).

### Troubleshooting

| Symptom | What to do |
| --- | --- |
| `brew: command not found` | Complete Homebrew's printed Next steps, then reopen Terminal if requested. |
| An empty command or `command not found` when using a `SUM3_...` variable | Repeat that variable's assignment. Variables from the guide belong to the Terminal session in which you set them. |
| CMake cannot find `CMakeLists.txt`, or the database cannot be opened | Return to the directory in step 3 and check `ls CMakeLists.txt data/examine.db`. |
| GMP/GMPXX cannot be found | Repeat dependency setup and the four-path check, then rerun the configuration block with the quoted paths. |
| CMake reports a different cached generator, compiler, or source directory | Use a fresh directory such as `build-macos-2` in the configuration, build, and all later executable paths. |
| A linker error mixes `arm64` with `x86_64` | Use a native Terminal and matching dependencies, then configure a fresh build directory. |
| C++20 features such as `std::bit_cast` are unavailable | Update the compatible Apple Command Line Tools; an older OS may need a newer compiler or OS before this project can build. |
| `Graphics viewer is Windows-only` | Use `--analyze` or `--inspect-index` for native CLI work, or try the optional original Python viewer. |
| `Output exists` or a refusal to overwrite | Create another session folder or choose a new output filename. |
| Python reports `no such table: scannedrange` | Launch from the supplied `data` directory so it opens the correct `examine.db`. |
| Audit findings differ from the current scan method | Read the audit categories and the historical-database notes; do not assume the bundled example is a current-method complete scan. |

For further options, run the relevant executable with `--help`. When asking
for help with a failure, include the first actual error, the command you ran,
and the outputs of `uname -m`, `sw_vers -productVersion`, and `pwd`.
