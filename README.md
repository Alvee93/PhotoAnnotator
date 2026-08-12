# PhotoAnnotator

![PhotoAnnotator](docs/images/PA_Browse.JPG)

**PhotoAnnotator** is a Qt desktop application that turns a folder of photos into a searchable
library. For each image it reads the EXIF metadata and enriches it with attributes derived from
external services and computer vision — **location**, **daylight phase**, **weather**, **calendar
event**, and the **people** in the photo — then lets you browse and filter your photos by any of
those attributes (e.g. every photo taken at *sunset*, in a given *city*, or during a particular
*event*).

> Built with C++17, Qt 5, and OpenCV. Architected in clean, layered modules — see
> [ARCHITECTURE.md](ARCHITECTURE.md).

---

## Screenshots

| Library | Manage |
|---------|--------|
| ![Library](docs/images/PA_Library.JPG) | ![Manage](docs/images/PA_Manage.JPG) |

---

## Features

- **EXIF extraction** — camera/lens metadata, dimensions, exposure, GPS, timestamps.
- **Daylight phase** — classifies the capture time into Sunrise/Morning/Noon/Afternoon/Sunset/Dusk/Night
  from the sun‑event times at the photo's location.
- **Historical weather** — the weather description at the place and time the photo was taken.
- **Reverse geocoding** — a human‑readable location from GPS coordinates, shown on an embedded map.
- **Calendar event** — the day's event from your Google Calendar (OAuth 2.0 device flow).
- **Face recognition** — detects and labels known people using OpenCV.
- **Searchable library** — filter by camera make, daylight, weather, location, person or event.

---

## Architecture at a glance

The application is a single executable organised into strictly‑layered modules under the `pa::`
namespace:

```
ui → services → net          ui → data → domain          ui → vision
        ↘ domain                                          app (config, leaf)
```

- **`ui`** — `MainWindow` (thin controller) and `LicenseDialog`.
- **`services`** — EXIF reading and the Daylight/Weather/Geocoding/Calendar API clients.
- **`net`** — a shared synchronous `HttpClient`.
- **`data`** — `DatabaseManager`, a repository over SQLite.
- **`vision`** — `FaceRecognizer` (OpenCV).
- **`domain`** — `ImageRecord`, the plain data model passed between layers.
- **`app`** — `AppConfig`, the single source of truth for paths, filters and API keys.

Full details, diagrams and data flows are in **[ARCHITECTURE.md](ARCHITECTURE.md)**.

---

## Tech stack

- **C++17**
- **Qt 5** — Widgets, SQL (SQLite), Network, WebEngine
- **OpenCV 2.4.13.x** — `objdetect` (Haar cascade) + `contrib` (LBPH `FaceRecognizer`)
- **[easyexif](https://github.com/mayanklahiri/easyexif)** — vendored EXIF parser (`third_party/easyexif`)

### External APIs

- [Sunrise‑Sunset API](https://sunrise-sunset.org/api)
- [Weatherbit API](https://www.weatherbit.io/)
- [Google Geocoding API](https://developers.google.com/maps/documentation/geocoding)
- [Google Calendar API](https://developers.google.com/calendar)

---

## Project layout

```
PhotoAnnotator/
├── PhotoAnnotator.pro          # qmake project
├── ARCHITECTURE.md
├── src/
│   ├── main.cpp
│   ├── app/        AppConfig.h
│   ├── domain/     ImageRecord.h
│   ├── data/       DatabaseManager.{h,cpp}
│   ├── net/        HttpClient.{h,cpp}
│   ├── services/   ExifReader, DaylightService, WeatherService,
│   │               GeocodingService, CalendarService
│   ├── vision/     FaceRecognizer.{h,cpp}
│   └── ui/         MainWindow, LicenseDialog (+ .ui forms)
├── third_party/easyexif/       # vendored exif.{h,cpp}
└── docs/images/                # screenshots
```

---

## Prerequisites

- **Qt 5.15.x** (msvc2019_64) including the **Qt WebEngine** module. *(WebEngine ships only as an
  MSVC build, so an MSVC toolchain is required.)*
- **OpenCV 2.4.13.x** Windows prebuilt (vc14), which includes the `contrib` face module.
- **Visual Studio Build Tools** (C++ / MSVC v142 or later; verified with VS 2022 v143).

> This repository has been built and run with Qt 5.15.2, OpenCV 2.4.13.6 and MSVC (VS 2022 Build
> Tools).

---

## Configuration

All machine‑ and account‑specific settings live in one place — **`src/app/AppConfig.h`**:

| Setting | Default |
|---------|---------|
| `databasePath()` | `m_managerV04.sqlite` (working directory) |
| `browseRootPath()` | `C:/` |
| `faceCascadePath()` | `C:\opencv\sources\data\haarcascades\haarcascade_frontalface_alt.xml` |
| `faceModelPath()` | `faces.yml` (working directory) |
| `weatherApiKey()` / `geocodingApiKey()` | `_weather_api_key_` / `_gmap_api_key_` (placeholders) |
| `googleClientId()` / `googleClientSecret()` | `_client_id_` / `_client_secret_` (placeholders) |

Replace the placeholder API credentials with your own keys to enable the network‑backed features.
Face recognition additionally requires a trained LBPH model (`faces.yml`) and the Haar cascade at
the configured path.

---

## Build

### Option A — Qt Creator
1. Open `PhotoAnnotator.pro` in Qt Creator.
2. Configure it with an **MSVC** Qt 5.15 kit.
3. Set `OPENCV_DIR` in `PhotoAnnotator.pro` to your OpenCV `build` folder.
4. Build and run.

### Option B — command line (MSVC)
```bat
:: from a Visual Studio "x64 Native Tools" command prompt, with Qt's bin on PATH
mkdir build && cd build
qmake ..\PhotoAnnotator.pro
nmake
```

Then ensure the OpenCV `bin` directory (e.g. `C:\opencv\build\x64\vc14\bin`) is on `PATH`, or run
`windeployqt` and copy the OpenCV DLLs next to the executable.

> **Note (paths with spaces):** the `.pro` sets `CONFIG += no_batch` for `win32‑msvc` so the build
> works when the project lives under a path containing spaces.

---

## Roadmap / known limitations

Tracked in the project's [GitHub issues](https://github.com/Alvee93/PhotoAnnotator/issues). Notable items:

- **Person enrollment from the UI** — type a name, (re)train the face model, and pre‑fill name
  suggestions from recognition. The architecture reserves a seam for this (see ARCHITECTURE.md §6).
- Upgrade off end‑of‑life OpenCV 2.4.x (#26).
- Broaden EXIF orientation handling beyond the single rotation case (#24).
- Make hard‑coded paths fully relative/configurable (#16, #22).
- Add automated tests and CI (#25).

---

## License

Licensed under the MIT License — see the [LICENSE](LICENSE) file.

The vendored EXIF parser in `third_party/easyexif` is © Mayank Lahiri, BSD‑licensed.
