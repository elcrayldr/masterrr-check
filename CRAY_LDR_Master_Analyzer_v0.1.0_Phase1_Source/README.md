# CRAY LDR — MASTER ANALYZER

Plugin profesional de medicion y analisis de audio para mastering (**Fase 1: Diseno visual y prototipo de interfaz**).

## Estado de la Fase 1
- **Solo paso directo de audio (pass-through estereo):** no introduce ganancia, compresion, limitacion, EQ ni modificacion de fase.
- **Datos de demostracion (`DEMO`):** mientras no se implemente el motor DSP en la Fase 2, la interfaz utiliza `DemoDataGenerator` con `AnalysisSnapshot::isSimulated = true` y una insignia visible `DEMO`.
- **Tres vistas diferenciadas:**
  - `MINIMAL`: franja panoramica compacta con Loudness, Sample/True Peak, Vectorscopio + Correlacion y Balance Tonal.
  - `ESTANDAR`: cuatro paneles equilibrados (`LOUDNESS / DINAMICA`, `PICOS`, `CAMPO ESTEREO`, `BALANCE TONAL`) + barra inferior de `AVISOS` e `HISTORIAL`.
  - `PRECISION`: cuatro paneles superiores + barra intermedia de `AVISOS / HISTORIAL` + analizador `ESPECTRO Y REFERENCIA` (FFT logaritmico 20 Hz–20 kHz, L/R y M/S, Freeze).

## Arquitectura del proyecto
- `Source/PluginProcessor.h/.cpp` — Procesador VST3/Standalone pass-through y persistencia de estado.
- `Source/PluginEditor.h/.cpp` — Editor redimensionable que coordina las tres vistas.
- `Source/Core/AnalysisData.h` — Estructuras de datos desacopladas del motor DSP.
- `Source/Core/Presets.h/.cpp` — Perfiles orientativos configurables (`Streaming`, `Reggaeton`, `Trap`, `Hip-Hop / Boom Bap`, `Pop`, `Personalizado`).
- `Source/Core/SessionState.h/.cpp` — Estado de vista, preset, targets, hold, mono check, freeze, avisos e historial.
- `Source/Core/DemoDataGenerator.h/.cpp` — Generador de datos simulados para la Fase 1.
- `Source/UI/Theme/CrayTheme.h/.cpp` — Paleta CRAY LDR y `LookAndFeel` personalizado.
- `Source/UI/Components/` — `HeaderBar`, `LoudnessPanel`, `PeaksPanel`, `StereoPanel`, `TonalBalancePanel`, `SpectrumPanel`, `AlertsHistoryBar`, `SettingsOverlay`.
- `Preview/index.html` — Prototipo visual interactivo para revisar las tres vistas sin necesidad de compilar.

## Compilacion Windows VST3 (x64)
Requisitos: Visual Studio 2022 (MSVC), CMake 3.22+, Git (o `JUCE_DIR` local apuntando a JUCE 8.0.6).

```powershell
cmake --preset win-x64-release
cmake --build --preset win-x64-release --parallel
```

Tambien se incluye `.github/workflows/build.yml` para compilar en `windows-2022` via GitHub Actions.

> **Nota de esta entrega:** En este equipo local no estan instalados `cmake`, `git` ni `MSVC`, por lo que la compilacion del binario `.vst3` y las pruebas en FL Studio 26 / Cubase 13 quedan pendientes para un entorno con Visual Studio 2022 o GitHub Actions.
