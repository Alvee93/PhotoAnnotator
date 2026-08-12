# PhotoAnnotator — Architecture

This document describes the architecture of PhotoAnnotator after its re-architecture
into a layered, modern‑C++ structure. It covers the design goals, the layering and
dependency rules, each module's responsibility, the runtime data flows, the build
configuration, how the project's tracked GitHub issues were handled, and the design seam
reserved for the future face‑enrollment feature.

---

## 1. Overview

PhotoAnnotator is a Qt 5 desktop application that turns a folder of photos into a searchable
library. For each image it reads the EXIF metadata and derives extra attributes from external
services — the daylight phase (sunrise‑sunset.org), historical weather (Weatherbit), a
human‑readable location (Google Geocoding), the day's calendar event (Google Calendar), and the
people in the photo (OpenCV face recognition). Everything is persisted to a local SQLite database
and can be browsed/filtered by any of those attributes.

The application is a single executable built with **qmake**. The code is organised as a set of
**layers** with a strict, one‑directional dependency flow, all under the top‑level `pa::`
namespace.

---

## 2. Design goals

The rewrite preserves behaviour while addressing the structural problems of the original:

| Goal | How it is achieved |
|------|--------------------|
| **Separation of concerns** | UI, persistence, networking, external services, computer vision and domain data each live in their own layer/folder. |
| **No global state** | The database handle, the service objects and all "current selection / filter" values were file‑scope globals; they are now members of `MainWindow`, the single owner of a session. |
| **Readable, type‑safe data flow** | A 38‑parameter `addImg()` call is replaced by a single `ImageRecord` aggregate; a stringly‑typed `"datetime,lat,long,"` round‑trip is replaced by a typed `CaptureInfo`. |
| **One place for configuration** | Hard‑coded paths, filters and API keys are centralised in `AppConfig`. |
| **Testability** | Because `MainWindow` owns its collaborators as members rather than reaching for globals, those collaborators are an injection seam for tests and for the future enrollment feature. |
| **Modern C++** | `pa::` nested namespaces (C++17), `#pragma once`, RAII file reading, `enum`/struct aggregates, qualified names instead of `using namespace std;` in headers. |

---

## 3. Layered architecture

```
                         ┌────────────────────────────┐
                         │            ui               │   MainWindow, LicenseDialog
                         │  (presentation / control)   │   + Qt Designer .ui forms
                         └─────────────┬───────────────┘
                                       │ depends on
        ┌───────────────┬─────────────┼───────────────┬───────────────┐
        ▼               ▼             ▼               ▼               ▼
 ┌────────────┐ ┌──────────────┐            ┌──────────────┐ ┌──────────────┐
 │    data    │ │   services   │            │    vision    │ │     app      │
 │ Database-  │ │ Exif/Daylight│            │ FaceReco-    │ │  AppConfig   │
 │ Manager    │ │ Weather/Geo/ │            │ gnizer       │ │ (constants)  │
 │            │ │ Calendar     │            │              │ │              │
 └─────┬──────┘ └──────┬───────┘            └──────┬───────┘ └──────────────┘
       │               │ depends on                │
       │               ▼                           │
       │        ┌──────────────┐                   │
       │        │     net      │                   │
       │        │  HttpClient  │                   │
       │        └──────────────┘                   │
       │               │                           │
       ▼               ▼                           ▼
 ┌──────────────────────────────────────────────────────────┐
 │                          domain                           │   ImageRecord (pure data)
 └──────────────────────────────────────────────────────────┘

 third_party/easyexif  ── vendored EXIF parser, used by services/ExifReader
```

**Dependency rules (enforced by convention):**

- `ui` orchestrates everything below it; nothing depends on `ui`.
- `services` depend on `net` (HTTP) and `domain` (data); they never touch the database or the UI.
- `data` depends only on `domain`.
- `domain` and `app` are leaves — they depend on nothing in the project.
- `vision` depends only on `app` (for paths) and OpenCV.
- No layer ever depends on a layer above it.

---

## 4. Module responsibilities

### `src/app` — configuration
- **`AppConfig`** — a struct of static accessors that is the single source of truth for the
  SQLite filename, the file‑browser root and image filters, the Haar‑cascade and model paths, the
  external API‑key placeholders and the assumed UTC offset. Replaces magic literals that were
  previously scattered across five files.

### `src/domain` — data model
- **`ImageRecord`** — a plain aggregate carrying every EXIF field plus the five derived
  annotations (daylight, weather, location, person tags, event). It is the currency passed between
  the EXIF reader, the services and the database. Members are default‑initialised so a
  partially‑filled record is always valid.

### `src/data` — persistence
- **`DatabaseManager`** — a thin repository over one SQLite connection and the single `images`
  table. Exposes CRUD plus the read queries that drive the views and filter combo boxes. Read
  methods return an **already‑executed** `QSqlQuery`, so the UI binds results directly (the
  original executed every read twice). Also defines **`CaptureInfo`**, the typed result of
  `captureInfo()`.

### `src/net` — networking
- **`HttpClient`** — a minimal synchronous HTTP helper (`get`, `postForm`) that encapsulates the
  blocking `QEventLoop`/`QNetworkAccessManager` idiom the four services each used to hand‑roll.
  The blocking‑on‑the‑GUI‑thread behaviour is intentionally retained; this is a de‑duplication,
  and a future migration to async I/O would change this one class instead of five call sites.

### `src/services` — external integrations
- **`ExifReader`** — reads an image file (via `QFile`, RAII) and maps the easyexif result onto an
  `ImageRecord`.
- **`DaylightService`** — classifies the capture hour into a daylight phase via sunrise‑sunset.org.
- **`WeatherService`** — fetches the historical weather description via Weatherbit.
- **`GeocodingService`** — reverse‑geocodes coordinates to a place name via Google Geocoding.
- **`CalendarService`** — implements the Google OAuth 2.0 *device* flow and reads the day's event;
  the per‑session OAuth state (device code, user code, access token) lives as members here.

### `src/vision` — computer vision
- **`FaceRecognizer`** — detects faces with a Haar cascade and identifies them with a pre‑trained
  LBPH recognizer; annotates a copy of the image. The label→name mapping is isolated behind a
  private seam (see §6).

### `src/ui` — presentation
- **`MainWindow`** — the thin controller. Owns the file‑system models and the collaborators above,
  wires the Qt Designer widgets (auto‑connected `on_<object>_<signal>()` slots) to the pipeline,
  and drives the browse/library views.
- **`LicenseDialog`** — the About/License dialog (pure Designer form).

### `third_party/easyexif` — vendored
- **`exif.{h,cpp}`** — Mayank Lahiri's easyexif parser, unchanged. Kept apart from first‑party code
  because it is externally maintained.

---

## 5. Runtime data flows

### 5.1 Add a photo to the library ("Add to Library")
```
MainWindow::on_pushButton_clicked()
   └─ if not already stored → extractAndStore(path)
        ├─ ExifReader.read(path)                → ImageRecord (EXIF fields)
        ├─ DaylightService.classify(lat,lon,dt)  → daylightStatus   ┐ only when EXIF parsed;
        ├─ WeatherService.describe(lat,lon,dt)    → weatherStatus    │ each is a blocking
        ├─ GeocodingService.reverseGeocode(...)   → location         ┘ network call
        └─ DatabaseManager.addImg(record)         → INSERT one row
   └─ orientationTransform(path) → preview pixmap
   └─ showImageMetadata / showImageResults / refreshComboBoxes
```

### 5.2 Browse & filter the library
```
combo box changed → MainWindow stores the filter value → refreshResults()
   └─ DatabaseManager.pathsForAttributes(make,daylight,weather,location,person,event)
        → SELECT path ... WHERE 1=1 AND <each non-empty filter>
   └─ results bound to the list view
refreshComboBoxes() repopulates each combo from DatabaseManager.all<Attribute>()
```

### 5.3 Select a library photo
```
MainWindow::on_listView_2_activated(index)
   ├─ DatabaseManager.captureInfo(path) → CaptureInfo{dateTimeOriginal, lat, lon}
   ├─ if coordinates present → load Google Maps in the embedded QWebEngineView
   ├─ orientationTransform(path) → rotated preview
   └─ DatabaseManager.allData(path) → metadata table
```

### 5.4 Calendar event & face recognition (on demand)
```
"Login"      → CalendarService.requestDeviceCode() → show user code + google.com/device
"Get event"  → CalendarService.fetchAccessToken(); eventOn(date) → event summary
"Get person" → FaceRecognizer.predictFaces(QPixmap→cv::Mat) → comma-joined names
```

---

## 6. Future feature seam — person enrollment & name suggestions

A planned feature will let the user **type a person's name in the UI**, use it to **create/update
the trained face model**, and **pre‑fill name suggestions** from face recognition. The
architecture reserves a clean seam for it without implementing it:

- `FaceRecognizer::labelNames()` is the single private method that today returns a **hard‑coded**
  `label → name` map. The feature replaces this body with names the user enters and that are
  **persisted** (e.g. a new `persons` table in `DatabaseManager`, keyed by LBPH label).
- Detection (`CascadeClassifier`) is already separable from recognition (`predict`), so an
  `enroll(name, samples)` / `train()` / `update()` entry point slots in alongside `predictFaces()`
  without disturbing the detection path.
- `MainWindow` already owns `FaceRecognizer` and the person text field, so the UI → model → DB wiring
  is a localised change in the controller.

The current behaviour (hard‑coded names, model re‑saved on every recognition call) is preserved
verbatim and tagged `// Issue #17` so the feature work is explicit.

---

## 7. Build & toolchain

- **Build system:** qmake (`PhotoAnnotator.pro`), `CONFIG += c++17`.
- **Verified toolchain:** Qt **5.15.2** (msvc2019_64, with `qtwebengine`), OpenCV **2.4.13.6**
  (vc14 prebuilt), MSVC (Visual Studio 2022 Build Tools, v143).
- **OpenCV location:** `OPENCV_DIR` in the `.pro` (libs `opencv_*2413[d]`); override per machine.
- **Include roots:** `INCLUDEPATH += $$PWD/src $$PWD/third_party`, so modules are included as
  `data/DatabaseManager.h`, `easyexif/exif.h`, etc.
- **`CONFIG += no_batch` (win32‑msvc):** nmake's batch inference rules silently fail to match
  source directories that contain spaces (this project lives under `…/Md Alvee Noor/…`). `no_batch`
  emits an explicit, space‑safe compile rule per file.

The refactored project compiles and links with zero warnings, launches, opens the database,
creates the schema and populates the filter combo boxes on startup.

---

## 8. Issue handling

Architectural issues that are a natural part of the re‑architecture were corrected and tagged with
`// Issue #NN` in the code. Behavioural/functional issues were **preserved unchanged** and tagged
as tracked future work, so the rewrite does not silently close them.

| # | Issue | Class | Treatment |
|---|-------|-------|-----------|
| 15 | DB queries executed twice on read path | architectural | **Fixed** — `data` executes once; UI binds the result. |
| 16 | Haar cascade path hard‑coded | architectural | **Centralised** in `AppConfig` (still machine‑specific; relative/configurable path remains the future fix). |
| 17 | Face labels hard‑coded + rewritten each call | face logic / future feature | **Preserved**, isolated behind the enrollment seam (§6). |
| 18 | OAuth device flow does not poll | behavioural | **Preserved**, tagged. |
| 19 | Weather hour window invalid / unpadded | behavioural | **Preserved**, tagged. |
| 20 | `createTable()` misleading return | architectural | **Fixed** — `CREATE TABLE IF NOT EXISTS`, honest bool, renamed `ensureSchema()`. |
| 21 | `using namespace std;` in headers | architectural | **Fixed** — headers fully qualify names. |
| 22 | Hard‑coded `C:/` root & platform assumption | architectural | **Centralised** in `AppConfig`. |
| 23 | Project name/metadata mismatch | architectural | **Fixed** — `PhotoAnnotator.pro`, `TARGET = PhotoAnnotator`. |
| 24 | EXIF orientation only handles case 6 | behavioural | **Preserved**, tagged. |
| 25 | No tests/CI | tooling | **Not added** (out of scope); architecture made testable via the DI seam. |
| 26 | OpenCV 2.4.x end‑of‑life | dependency | **Preserved** 2.4.x, tagged. |

---

## 9. Testability (note on Issue #25)

No automated tests are added, but the structure now makes them feasible: the layers below `ui`
are plain classes with explicit inputs/outputs (`DatabaseManager` against an in‑memory SQLite,
the services against a faked `HttpClient`, `ExifReader` against sample files). Introducing a Qt
Test target and CI is a self‑contained follow‑up that no longer requires touching global state.
