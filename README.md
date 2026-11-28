# Cicada 221B

A desktop recreation of the Cicada 221B authentication, main panel and POST screens, built with
**C++20**, **Dear ImGui** and **Direct3D 11**. It runs as a plain Win32 window (no
GLFW/SDL), so the only runtime dependency is the GPU driver.

![login](login_page.png)
![main panel](main-page.png)

## Features

- **Login page** matching `login_page.png`: wordmark, serif typography, dark
  bordered inputs, and a procedurally drawn spinning green wireframe globe.
- **Registration page** matching `registration_page.png`: window-style dialog,
  light-grey filled inputs, calendar date picker, official/badge logic, avatar
  upload and inline field validation.
- **Main panel** matching `main-page.png`: butterfly header with a hamburger
  account menu, a large serif greeting, and four hoverable section cards
  (`POST`, `SEARCH`, `ABOUT US`, `LATEST`) using the animated artwork from
  `assets/`. The account menu keeps sign-out reachable.
- **Local accounts** stored as JSON (`data/users.json`) with salted SHA-256
  password hashes.
- **POST page** matching `post-page.png`: profile and contribution count,
  word-wrapped description, removable tags, preview, anonymous toggle and
  multi-select document attachments. Posts are saved locally in `data/posts.json`.
- **Search / case archive**: a two-pane library with live search, tag filters,
  personal cases, attachment filtering and chronological sorting. Select any
  case to read its complete account and open its evidence.
- **About Us**: credits **Angela Faye Nicole S. Lopez** as program creator,
  explains the primary Cicada 3301 inspiration and the Sherlock Holmes / 221B
  influence, and presents the C++20, Dear ImGui, JSON and Windows graphics stack.
- **Latest**: a newest-first timeline of published cases, with account excerpts,
  tags, attachment counts, archive statistics and direct access to the case viewer.
- Everything visual is data-driven from `config/ui.json` (colors, globe density,
  fonts, window sizing).

## Requirements

| | |
|---|---|
| OS | Windows 10 / 11 |
| Compiler | MinGW-w64 GCC (tested with CLion's bundled GCC 15.2) or MSVC 2022 |
| Build | CMake ≥ 3.24, Ninja (or any CMake generator) |
| GPU | Direct3D 11 capable (falls back to WARP software rendering) |

Fonts are read from `C:/Windows/Fonts` (`georgia.ttf`, `timesbd.ttf`,
`segoeui.ttf`, `arial.ttf`, `arialbd.ttf`, `consola.ttf`); paths are configurable in
`config/ui.json`.

## Build in CLion

1. Open the project folder in CLion.
2. Let CLion reload CMake (it picks up `CMakeLists.txt` automatically).
3. Select the `cicada_221b` target and press **Run**.

CLion's bundled MinGW toolchain is detected out of the box — no extra setup.

## Build from the command line

With CLion's bundled toolchain:

```powershell
$cmake = "C:\Users\<you>\AppData\Local\Programs\CLion 2026.3.0.1\bin\cmake\win\x64\bin\cmake.exe"

& $cmake -S . -B cmake-build-debug -G Ninja `
    -DCMAKE_MAKE_PROGRAM="C:/Users/<you>/AppData/Local/Programs/CLion 2026.3.0.1/bin/ninja/win/x64/ninja.exe" `
    -DCMAKE_CXX_COMPILER="C:/Users/<you>/AppData/Local/Programs/CLion 2026.3.0.1/bin/mingw/bin/c++.exe" `
    -DCMAKE_BUILD_TYPE=Debug

& $cmake --build cmake-build-debug --target cicada_221b -j 8
```

The executable lands in `cmake-build-debug\cicada_221b.exe`. On MinGW the
required runtime DLLs (`libstdc++-6.dll`, `libgcc_s_seh-1.dll`,
`libwinpthread-1.dll`) are copied next to the exe automatically, so it can be
launched from Explorer too.

## Running

```powershell
.\cmake-build-debug\cicada_221b.exe                  # opens the login page
.\cmake-build-debug\cicada_221b.exe --page=register  # opens the sign-up dialog
```

`Enter` submits the focused form, `Esc` closes the sign-up dialog, and the red
traffic light or the window close button returns to the login page. A successful
sign-in opens the main panel; the hamburger button opens the account menu with
the signed-in user and **Sign out**.

### First launch

Use **Sign up** to create an account. Local accounts, cases, avatars and
attachments are excluded from Git; their JSON stores are created on launch.
Existing local data is not changed when building or updating the project.

### Creating a post

Open **POST** from the main panel. Write a description, add tags with Enter or
commas, and click a tag to remove it. **Select File** accepts up to eight
attachments, including PDF, Word, text, spreadsheets, presentations and images;
the picker also offers an all-files filter. Click an attached filename to remove it.
Use **Preview** to review the draft and **Upload** to save it and return home.

The hamburger menu offers **Back to home** and **Sign out**. Returning home
preserves the draft for this session; publishing or signing out clears it.
The six reference tags are prefilled and can be removed.

## JSON data

### `data/users.json`

```json
{
  "schema": 1,
  "users": [
    {
      "id": "075dc66308788a77c306cf78",
      "full_name": "Sherlock Holmes",
      "email": "sherlock@bakerstreet.uk",
      "username": "sherlock",
      "password_salt": "2e98cfadea5cf72f12c6e70ae8c79268",
      "password_hash": "fa617ff69c3bed040193a58d52dc70e948f4e1b690a4cd4aa6dfafc66d140344",
      "date_of_birth": "2000-01-15",
      "is_official": true,
      "badge_number": "221B",
      "access_code": "N/A",
      "avatar_path": "",
      "created_at": "2026-11-14T08:47:15Z"
    }
  ]
}
```

- `password_hash` is `SHA-256(password_salt + ":" + password)` in lowercase hex.
- `avatar_path` is relative to the project root; uploaded pictures are copied to
  `data/avatars/`.
- Writes are atomic: the store writes `users.json.tmp` and then renames it.

### `data/posts.json`

Stores a `schema` version and a `posts` array. Each post records its ID, author,
anonymous flag, description, tags, UTC creation time and attachment metadata
(`name`, project-relative `path`, and byte `size`). Attachments are copied into
`data/posts/<post-id>/`, so the originals can be moved afterwards.

Anonymous mode hides the author in the preview; the local JSON still retains
the author for contribution counting. This is local storage, not a public upload
service or a privacy boundary.

### Searching and viewing cases

Open **SEARCH** on the main panel. Every published post becomes a case; its
opening line is used as its display title, without changing the stored data.
The archive uses the existing `data/posts.json`—no separate case database or
fictional cases are added.

- Search updates as you type. Each whitespace-separated word must match somewhere
  in the description, tags, public author, case ID, date or attachment filenames.
  English letter matching is case-insensitive; file contents are not indexed.
- Combine a tag with **My cases** and **With attachments**, and sort newest or
  oldest first. Click a tag inside a case to filter the archive by it.
- Select a result to read the full account in the independently scrollable viewer.
  **Ctrl+F** focuses search; **Clear** resets the query, filters and sort.
- **Refresh** reloads local JSON; a failed refresh keeps the current archive.
  **New case** opens the POST composer.
- **Open attachment** opens recognized documents/images in the default Windows
  application. Other file types open their containing folder instead. Missing
  files and paths outside `data/posts/` are rejected. Only open files you trust.

Anonymous cases display “Anonymous,” and their stored author identities are not
searched or shown in the viewer. **My cases** still includes your own anonymous
posts. The JSON continues to retain authors locally as described above.

### Tests

```powershell
cmake --build cmake-build-debug --target case_search_tests
ctest --test-dir cmake-build-debug --output-on-failure
```

Search tests cover combined filters, sorting, public/anonymous author handling,
case IDs, filenames, tags, empty results and UTF-8-safe display titles.

### About Us and Latest

Both pages are reachable from the main panel. Their header and hamburger menu
provide navigation back home, into the case archive or to the POST composer.

**Latest** uses the same local post store as Search, ordered by creation time.
Click a timeline entry to open that exact case in the viewer, clearing any old
search filters. **With attachments** narrows the timeline, and **Refresh archive**
reloads JSON without dropping the current archive on a read failure. Anonymous
authors remain hidden. This is a local case feed, not an external news service.

### `config/ui.json`

| Section | Keys |
|---|---|
| `app` | `title`, `design_width`, `design_height`, `min_width`, `min_height` |
| `theme` | `background`, `surface`, `surface_hover`, `surface_raised`, `border`, `border_hover`, `text`, `text_muted`, `text_faint`, `accent`, `button`, `button_hover`, `button_text`, `error`, `success`, `card_border`, `card_border_hover` |
| `globe` | `meridians`, `parallels`, `segments`, `speed`, `thickness`, `glow`, `color` |
| `typography` | `serif`, `serif_bold`, `sans`, `sans_regular`, `sans_bold`, `mono` (absolute font paths) |

Colors accept `[r, g, b, a]` floats in `0..1` or `0..255`. Any missing or invalid
value silently falls back to the built-in default, so a broken config can never
prevent the app from opening.

## Project layout

```
main.cpp                 Win32 window, D3D11 device, ImGui frame loop
src/app.cpp/.h           page routing, form state, persistence, toasts
src/login_page.cpp       login layout
src/register_page.cpp    sign-up dialog + date picker + avatar upload
src/main_page.cpp        post-login main panel with section cards and account menu
src/post_page.cpp        post composer, tags, preview and attachment controls
src/search_page.cpp      searchable case library and full case viewer
src/section_pages.cpp    About Us, Latest timeline and shared section navigation
src/case_search.cpp/.h    search, filtering, sorting and public case labels
src/posts.cpp/.h         JSON post store and attachment filename helpers
src/auth.cpp/.h          SHA-256, validation, JSON user store
src/widgets.cpp/.h       custom inputs, buttons, select, calendar, avatar
src/globe.cpp/.h         procedural wireframe globe
src/theme.cpp/.h         JSON theme + font loading
src/assets.cpp/.h        project-root detection, D3D11 texture loader, file picker
config/ui.json           theme / layout configuration
data/users.json          local account database
data/posts.json          local post database
data/posts/              copied post attachments
third_party/             Dear ImGui v1.92.9b, nlohmann/json v3.12.0, stb_image
tests/                   automated case search tests
```

## Security note

This is a **prototype**, not a secure credential store. Passwords are protected
with a single SHA-256 round plus a random per-user salt, which is far too fast to
resist offline guessing, and the user list is a plaintext, world-readable JSON
file. For anything real, move authentication server-side and use Argon2id /
scrypt / PBKDF2 with a proper work factor.
