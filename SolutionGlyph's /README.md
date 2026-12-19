# Building and Rendering Solution Chain Glyph Movies on macOS

A step-by-step guide to compiling the Solution Chain Glyphs renderer natively on macOS and generating MP4 movies from PNG frames.

This guide is based on a successful installation and execution on:

- **Computer:** MacBook Pro (Apple Silicon M1 Pro)
- **Operating system:** macOS 14.7
- **Compiler:** Apple Clang 16.0.0
- **C++ standard:** C++20
- **Video encoder:** FFmpeg 9.1
- **Archive extractor:** Unarchiver (`unar`)

The instructions should also be applicable to other Apple Silicon Macs. Some details may differ on Intel Macs or other macOS versions.

---

## 1. Overview

The original Solution Chain Glyphs distribution includes Windows-specific files, such as:

- `SolutionChainGlyphs.exe`
- `.bat` build and rendering scripts
- Windows runtime DLLs

These files are not directly executable on macOS.

Fortunately, the project also contains its C++ source code (`main.cpp`) and a `CMakeLists.txt`. This makes it possible to compile a native macOS executable using Apple's Clang compiler.

The complete process consists of five stages:

1. Install the necessary development and video tools.
2. Extract the supplied archives.
3. Compile the C++ renderer for macOS.
4. Generate the PNG frames.
5. Assemble the frames into an MP4 video using FFmpeg.

The result is a standalone MP4 movie that can be played using QuickTime Player or other compatible video players.

---

## 2. Install the required tools

### 2.1. Install Homebrew

Homebrew is a package manager for macOS. It simplifies the installation of utilities that are not necessarily included with macOS.

Open Terminal and execute:

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

Follow the installation instructions.

On Apple Silicon Macs, Homebrew is normally installed in:

```text
/opt/homebrew
```

Make sure that Homebrew is accessible from your Terminal.

For Apple Silicon, if necessary, add the following lines to `~/.zprofile`:

```bash
echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
eval "$(/opt/homebrew/bin/brew shellenv)"
```

Verify the installation:

```bash
brew --version
```

### 2.2. Install FFmpeg

FFmpeg is used to assemble the rendered PNG frames into a video.

Install it with:

```bash
brew install ffmpeg
```

Verify:

```bash
ffmpeg -version
```

Also verify that FFprobe is available:

```bash
ffprobe -version
```

FFprobe is included with FFmpeg and will be used later to inspect the resulting video.

### 2.3. Install Unarchiver

If the supplied project files are distributed as `.rar` archives, install `unar`:

```bash
brew install unar
```

Verify:

```bash
unar -version
```

### 2.4. Verify the C++ compiler

Apple's Clang compiler is normally available through Xcode Command Line Tools.

Check:

```bash
clang++ --version
```

If the compiler is unavailable, install the command-line tools:

```bash
xcode-select --install
```

The tested environment reported:

```text
Apple clang version 16.0.0 (clang-1600.0.26.6)
Target: arm64-apple-darwin23.6.0
Thread model: posix
```

The `arm64` target confirms that the compiler is targeting Apple Silicon.

---

## 3. Extract the project archives

Place the downloaded `.rar` archives in your Downloads folder.

For example, the project may contain three archives:

- `SolutionChains.rar`
- `GlyphMovie.rar`
- `SolutionChainGlyphs.rar`

The filenames may differ depending on the distribution.

Open Terminal and navigate to Downloads:

```bash
cd ~/Downloads
```

Extract each archive into its own directory:

```bash
unar SolutionChains.rar -o SolutionChains
unar GlyphMovie.rar -o GlyphMovie
unar SolutionChainGlyphs.rar -o SolutionChainGlyphs
```

If the archive names differ, substitute their actual filenames.

You should now have a directory structure resembling:

```text
Downloads/
│
├── SolutionChains/
│
├── GlyphMovie/
│   ├── main.cpp
│   ├── CMakeLists.txt
│   ├── README.md
│   ├── Chains.sqlite
│   ├── SolutionChainGlyphs.exe
│   ├── build.bat
│   ├── render_movie.bat
│   ├── source/
│   └── ...
│
└── SolutionChainGlyphs/
```

**Important:** Keep `Chains.sqlite` in the same directory as `main.cpp` and the executable. If the SQLite database has accompanying `-wal` or `-shm` files, do not casually discard them. They may contain database state that has not yet been checkpointed.

The Windows executable and batch files are not needed for the native macOS build.

---

## 4. Compile the renderer natively on macOS

### 4.1. Navigate to the GlyphMovie directory

Execute:

```bash
cd ~/Downloads/GlyphMovie
```

Confirm that the C++ source file and database exist:

```bash
ls
```

You should be able to identify:

```text
main.cpp
Chains.sqlite
CMakeLists.txt
```

### 4.2. Compile the source code

Run:

```bash
clang++ -O3 -std=c++20 main.cpp -lsqlite3 -lz -o SolutionChainGlyphs
```

Explanation of the command:

| Argument | Purpose |
|---|---|
| `clang++` | Apple's C++ compiler |
| `-O3` | Enables high-level compiler optimisations |
| `-std=c++20` | Uses the C++20 language standard |
| `main.cpp` | Source file being compiled |
| `-lsqlite3` | Links the SQLite library |
| `-lz` | Links zlib for PNG compression |
| `-o SolutionChainGlyphs` | Names the resulting executable |

If compilation succeeds, there should be no error output.

Verify that the executable was created:

```bash
ls -lh SolutionChainGlyphs
```

For the tested build, the resulting executable was approximately 98 KB.

### 4.3. Troubleshooting: `std::jthread` compilation error

One compatibility issue was encountered during the actual macOS build.

The compiler returned:

```text
main.cpp:163:19: error: no member named 'jthread' in namespace 'std'
```

The relevant source code included:

```cpp
#include <thread>
```

However, compilation still failed at:

```cpp
std::vector<std::jthread> workers;
```

In the tested Apple Clang 16 environment, `std::jthread` was unavailable through the standard library implementation being used, even though the compiler accepted the C++20 flag.

The solution was to replace `std::jthread` with `std::thread`.

**Before making this change, inspect the worker-thread implementation.** This replacement is appropriate for the supplied version of `main.cpp` because the program explicitly joins every worker thread before proceeding.

The original code was:

```cpp
std::vector<std::jthread> workers;
workers.reserve(std::min(o.threads,count));

for(int i=0;i<std::min(o.threads,count);++i)
    workers.emplace_back(worker);

for(auto& t:workers)t.join();
```

Replace `std::jthread` with `std::thread`:

```bash
sed -i '' 's/std::jthread/std::thread/g' main.cpp
```

Verify:

```bash
grep -n 'vector<std::' main.cpp
```

The resulting declaration should be:

```cpp
std::vector<std::thread> workers;
```

**Why is this safe here?**

`std::jthread` automatically joins its thread when destroyed. Ordinary `std::thread` does not.

However, this particular renderer explicitly calls:

```cpp
for(auto& t:workers)t.join();
```

Consequently, the threads are joined before the vector is destroyed. This preserves the intended thread lifecycle.

Do not apply this replacement blindly to unrelated programs. If the program relies on automatic joining or stop-token behaviour, additional modifications may be necessary.

Now compile again:

```bash
clang++ -O3 -std=c++20 main.cpp -lsqlite3 -lz -o SolutionChainGlyphs
```

Verify the executable:

```bash
ls -lh SolutionChainGlyphs
```

At this point, the native macOS executable should be ready.

---

## 5. Generate the movie frames

The renderer generates individual PNG images. FFmpeg subsequently combines these images into a video.

For this example, the objective is to generate 900 frames using:

- Source ID: `12274`
- Branch: `xy`
- Multipliers: `100` through `999`
- Image dimensions: `1024 × 1024`
- Number of rendering threads: `8`

### 5.1. Run the renderer

Make sure you are still inside:

```text
~/Downloads/GlyphMovie
```

Execute:

```bash
./SolutionChainGlyphs \
  --db Chains.sqlite \
  --source-id 12274 \
  --branch xy \
  --movie \
  --start 100 \
  --end 999 \
  --size 1024 \
  --threads 8 \
  --out Frames
```

The arguments have the following meanings:

| Argument | Meaning |
|---|---|
| `--db Chains.sqlite` | Specifies the SQLite database |
| `--source-id 12274` | Selects the solution source |
| `--branch xy` | Selects the XY branch |
| `--movie` | Activates movie-frame generation |
| `--start 100` | Starting multiplier |
| `--end 999` | Ending multiplier |
| `--size 1024` | Image resolution |
| `--threads 8` | Number of rendering threads |
| `--out Frames` | Output directory for PNG frames |

The renderer should report the selected chain and the number of frames.

For this configuration, the expected output includes:

```text
900 frames
```

### 5.2. Monitor rendering progress

The program should periodically print progress messages:

```text
Rendered 1 / 900 frames
Rendered 25 / 900 frames
Rendered 50 / 900 frames
...
Rendered 900 / 900 frames
```

Wait until rendering finishes.

Do not close Terminal or interrupt the process while it is rendering.

### 5.3. Verify the generated frames

Check the first ten filenames:

```bash
ls Frames | head
```

Check the last ten:

```bash
ls Frames | tail
```

For the tested configuration, the filenames were:

```text
frame_000000.png
frame_000001.png
frame_000002.png
...
frame_000899.png
```

This confirms that the sequence is numbered continuously from 0 to 899.

The output directory should resemble:

```text
GlyphMovie/
│
├── Frames/
│   ├── frame_000000.png
│   ├── frame_000001.png
│   ├── frame_000002.png
│   ├── ...
│   └── frame_000899.png
│
├── main.cpp
├── Chains.sqlite
└── SolutionChainGlyphs
```

---

## 6. Assemble the PNG frames into an MP4 video

Now that the 900 PNG images have been generated, FFmpeg can assemble them into a video.

### 6.1. Run FFmpeg

From the `GlyphMovie` directory, execute:

```bash
ffmpeg -framerate 30 -start_number 0 -i Frames/frame_%06d.png \
  -c:v libx264 -preset slow -crf 15 \
  -pix_fmt yuv420p -movflags +faststart \
  Movies_Glyph_12274_xy_100-999.mp4
```

Explanation:

| Argument | Purpose |
|---|---|
| `-framerate 30` | Sets the input sequence to 30 frames per second |
| `-start_number 0` | Specifies that the first frame is numbered 0 |
| `-i Frames/frame_%06d.png` | Reads the six-digit PNG sequence |
| `-c:v libx264` | Uses the H.264 video encoder |
| `-preset slow` | Prioritises compression efficiency over encoding speed |
| `-crf 15` | Sets a high-quality encoding level |
| `-pix_fmt yuv420p` | Improves compatibility with common video players |
| `-movflags +faststart` | Moves MP4 metadata to the beginning for easier streaming |

The resulting file will be:

```text
Movies_Glyph_12274_xy_100-999.mp4
```

### 6.2. Expected video properties

With 900 frames at 30 frames per second:

\[
\text{Duration}=\frac{900}{30}=30\text{ seconds}.
\]

The expected video properties are:

| Property | Expected value |
|---|---|
| Container | MP4 |
| Video codec | H.264 |
| Resolution | 1024 × 1024 |
| Frame rate | 30 FPS |
| Frame count | 900 |
| Duration | 30 seconds |
| Quality setting | CRF 15 |
| Pixel format | yuv420p |

The actual file size will depend on the visual complexity of the rendered images.

---

## 7. Verify the resulting MP4

Use FFprobe to inspect the generated video:

```bash
ffprobe -v error \
  -show_entries format=duration,size \
  -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames \
  -of default=noprint_wrappers=1 \
  Movies_Glyph_12274_xy_100-999.mp4
```

The output should report values corresponding to:

```text
codec_name=h264
width=1024
height=1024
r_frame_rate=30/1
nb_frames=900
duration=30.000000
```

Some FFmpeg builds or container configurations may report `nb_frames=N/A`. In that case, explicitly count the decoded frames:

```bash
ffprobe -v error -count_frames \
  -select_streams v:0 \
  -show_entries stream=codec_name,width,height,r_frame_rate,nb_read_frames \
  -show_entries format=duration \
  -of default=noprint_wrappers=1 \
  Movies_Glyph_12274_xy_100-999.mp4
```

Look for:

```text
nb_read_frames=900
```

This confirms that all 900 frames are present in the encoded video.

---

## 8. Play the finished movie

To open the MP4 using the default macOS video player:

```bash
open Movies_Glyph_12274_xy_100-999.mp4
```

Alternatively, open Finder, navigate to the `GlyphMovie` directory and double-click the MP4.

You should now be able to watch the rendered solution-chain glyph animation.

---

## 9. Troubleshooting reference

### Problem 1: `command not found: brew`

Homebrew is either not installed or is not in the shell's PATH.

On Apple Silicon, try:

```bash
eval "$(/opt/homebrew/bin/brew shellenv)"
```

Then:

```bash
brew --version
```

### Problem 2: `command not found: unar`

Install the archive extractor:

```bash
brew install unar
```

### Problem 3: `no member named 'jthread' in namespace 'std'`

Inspect the source code and confirm whether it explicitly joins every worker thread.

For the supplied renderer, the verified workaround is:

```bash
sed -i '' 's/std::jthread/std::thread/g' main.cpp
```

Then recompile.

### Problem 4: `no such file or directory: Chains.sqlite`

Make sure you are inside the directory containing the database:

```bash
cd ~/Downloads/GlyphMovie
```

Then verify:

```bash
ls -lh Chains.sqlite
```

### Problem 5: `No matching chains`

The selected source ID, branch or database may not match the available records.

Check the database and consult the project's README for valid source IDs and branches. The example configuration in this guide uses source ID `12274` and branch `xy`.

### Problem 6: FFmpeg cannot find the PNG sequence

Check that the `Frames` directory exists:

```bash
ls Frames | head
```

The input pattern must match the actual filenames. This guide uses:

```text
frame_000000.png
frame_000001.png
...
```

Therefore, the correct FFmpeg pattern is:

```bash
Frames/frame_%06d.png
```

### Problem 7: FFprobe reports an unexpected frame count

Use:

```bash
ffprobe -v error -count_frames \
  -select_streams v:0 \
  -show_entries stream=nb_read_frames \
  -of default=noprint_wrappers=1 \
  Movies_Glyph_12274_xy_100-999.mp4
```

If fewer than 900 frames are reported, inspect the rendering output and confirm that all 900 PNGs exist.

---

## 10. Complete command reference

For convenience, here are the essential commands in execution order.

**Install dependencies:**

```bash
brew install ffmpeg unar
```

**Extract the archive:**

```bash
cd ~/Downloads
unar GlyphMovie.rar -o GlyphMovie
```

**Enter the project directory:**

```bash
cd ~/Downloads/GlyphMovie
```

**Apply the verified threading compatibility fix, if needed:**

```bash
sed -i '' 's/std::jthread/std::thread/g' main.cpp
```

**Compile:**

```bash
clang++ -O3 -std=c++20 main.cpp -lsqlite3 -lz -o SolutionChainGlyphs
```

**Render 900 frames:**

```bash
./SolutionChainGlyphs --db Chains.sqlite --source-id 12274 --branch xy --movie --start 100 --end 999 --size 1024 --threads 8 --out Frames
```

**Encode the video:**

```bash
ffmpeg -framerate 30 -start_number 0 -i Frames/frame_%06d.png \
  -c:v libx264 -preset slow -crf 15 \
  -pix_fmt yuv420p -movflags +faststart \
  Movies_Glyph_12274_xy_100-999.mp4
```

**Verify the video:**

```bash
ffprobe -v error -show_entries format=duration,size \
-show_entries stream=codec_name,width,height,r_frame_rate,nb_frames \
-of default=noprint_wrappers=1 Movies_Glyph_12274_xy_100-999.mp4
```

**Play the video:**

```bash
open Movies_Glyph_12274_xy_100-999.mp4
```

---

## 11. Final remarks

The central lesson is that a Windows-oriented C++ project does not necessarily require Windows to run.

When the original C++ source code and its dependencies are available, a native macOS build may be possible without using a virtual machine, Windows emulator or compatibility layer.

In this case, the successful solution involved:

1. Installing the necessary tools through Homebrew.
2. Using Apple's native Clang compiler.
3. Linking the SQLite and zlib libraries.
4. Addressing the `std::jthread` compatibility issue while preserving explicit thread joining.
5. Rendering the PNG frames locally.
6. Using FFmpeg to assemble the frames into an H.264 MP4.

The result was a successfully generated 30-second, 1024 × 1024 video containing 900 frames, running at 30 FPS.

**This procedure provides a reproducible starting point for other macOS users who want to build and use the Solution Chain Glyphs movie renderer without relying on the original Windows executable or batch scripts.**
