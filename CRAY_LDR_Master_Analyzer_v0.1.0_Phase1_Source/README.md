# CRAY LDR — MASTER ANALYZER

Plugin de medición y análisis para mastering. **Entrega actual: Fase 1 — interfaz, arquitectura y pass-through. No es todavía un analizador DSP funcional.**

## Estado real de esta entrega

- **Audio:** pass-through estéreo sin ganancia, EQ, compresión, limitación ni modificación intencionada de fase.
- **Datos:** las lecturas que aparecen en pantalla son generadas por `DemoDataGenerator`; `AnalysisSnapshot::isSimulated = true`. La insignia `DEMO` debe permanecer visible.
- **No medir como si fueran datos reales:** LUFS, RMS, LRA, crest factor, Sample Peak, True Peak, clipping, correlación, vectorscopio, balance tonal y espectro son actualmente datos simulados.
- **Vistas:** MINIMAL, ESTANDAR y PRECISION están implementadas como layouts de interfaz.
- **DSP real:** pendiente de la Fase 2.

## Vistas

- `MINIMAL`: franja panorámica compacta con Loudness, Sample/True Peak, vectorscopio/correlación y balance tonal.
- `ESTANDAR`: cuatro paneles principales y barra inferior de avisos/historial.
- `PRECISION`: cuatro paneles superiores, avisos/historial y panel de espectro con referencia y controles L/R, M/S y Freeze.

## Arquitectura

- `Source/PluginProcessor.h/.cpp`: procesador VST3/Standalone, pass-through y persistencia de estado.
- `Source/PluginEditor.h/.cpp`: editor redimensionable y coordinación de vistas.
- `Source/Core/AnalysisData.h`: estructuras de datos de análisis.
- `Source/Core/Presets.h/.cpp`: perfiles orientativos Streaming, Reggaeton, Trap, Hip-Hop/Boom Bap, Pop y Personalizado.
- `Source/Core/SessionState.h/.cpp`: vista, presets, objetivos, hold, mono check, freeze, avisos e historial.
- `Source/Core/DemoDataGenerator.h/.cpp`: generador de datos simulados de Fase 1.
- `Source/UI/Theme/`: paleta CRAY LDR y LookAndFeel.
- `Source/UI/Components/`: componentes de la interfaz.
- `Preview/index.html`: prototipo visual de las tres vistas.

## Compilación Windows VST3 x64

Requisitos: Visual Studio 2022, CMake 3.22+ y conexión a Internet para descargar JUCE 8.0.6 mediante CMake FetchContent.

El workflow `.github/workflows/windows.yml` compila directamente esta carpeta de fuentes (no el ZIP archivado) y genera el artefacto:

`CRAY-LDR-Master-Analyzer-VST3-Windows-x64`

Compilación local desde esta carpeta:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCRAY_BUILD_STANDALONE=OFF
cmake --build build --config Release --target CrayLdrMasterAnalyzer_VST3 --parallel
```

Salida esperada:

`build/CrayLdrMasterAnalyzer_artefacts/Release/VST3/`

## Pendiente antes de considerar el plugin terminado

1. Motor de loudness conforme a ITU-R BS.1770 / EBU R128: K-weighting, gating, Momentary, Short-Term, Integrated y LRA.
2. Sample Peak y True Peak mediante reconstrucción/oversampling; separar dBFS y dBTP.
3. RMS, crest factor y métricas de dinámica calculadas desde el audio real.
4. Correlación L/R, balance, anchura, suma mono y vectorscopio calculados desde muestras reales.
5. FFT real con escala logarítmica correcta, modos L/R y M/S, peak trace y freeze.
6. Balance tonal derivado del espectro medido; referencias configurables y documentadas, no valores universales por género.
7. Historial de lecturas real, hold coherente y persistencia completa de parámetros.
8. Pruebas de carga, pass-through y traducción en FL Studio 26 y Cubase 13.

**No anunciar ni utilizar esta versión como medidor de mastering fiable hasta completar la Fase 2 y validar las mediciones con señales de prueba conocidas.**
