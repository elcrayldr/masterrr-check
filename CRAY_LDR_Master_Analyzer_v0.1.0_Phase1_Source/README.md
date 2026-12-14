# CRAY LDR — MASTER ANALYZER

Plugin VST3 de medición y análisis para mastering. **Estado: motor DSP en tiempo real conectado; validación de conformidad y pruebas de DAW todavía pendientes.**

## Mediciones conectadas a la señal de entrada

- **Sample Peak L/R:** pico de muestra por bloque y Peak Hold, en dBFS.
- **True Peak L/R:** estimación mediante sobremuestreo FIR 4x, en dBTP, con lectura de bloque y hold.
- **RMS L/R y estéreo:** estimación suavizada en dominio de potencia con constante de 750 ms para evitar saltos por tamaño de bloque.
- **Loudness K-weighted:** Momentary (400 ms), Short-Term (3 s) e Integrated, con bloques de 400 ms y salto de 100 ms; gating absoluto -70 LUFS y relativo -10 LU.
- **LRA:** observaciones Short-Term de 3 s a 10 Hz, con gating -70 LUFS / -20 LU y percentiles P95-P10; histograma incremental de 0,1 LU para evitar escaneos largos en el hilo de audio.
- **Crest Factor:** Sample Peak menos RMS estéreo calculados sobre la misma ventana fija de 400 ms.
- **PSR:** máximo True Peak de la ventana móvil de 3 s menos Short-Term LUFS de 3 s. No es PLR (True Peak menos Integrated LUFS).
- **Estéreo:** correlación L/R, balance, anchura Mid/Side, pérdida al sumar a mono y traza de vectorscopio.
- **FFT:** ventana Hann de 4096 muestras, salto de 1024, 128 bandas logarítmicas y vistas L/R o Mid/Side.
- **Bandas RMS:** 20–120 Hz, 120 Hz–2 kHz, 2–7.5 kHz y 7.5–20 kHz. Son niveles por banda, no una curva de balance tonal calibrada contra una referencia.
- **Historial y alertas:** lecturas reales del motor DSP. Los interruptores de avisos se respetan y sus preferencias se guardan en el estado del plugin.
- **CAPTURAR:** cada pulsación guarda una instantánea nueva de todas las mediciones y la guía para poder leerlas sin que cambien. No detiene ni altera el audio. Si se pulsa antes de que llegue señal, captura el primer frame válido.\n- **EN VIVO:** vuelve a mostrar los valores en tiempo real.
- **FREEZE:** conserva el último frame FFT válido hasta desactivarlo.
- **RESET:** antes de un tema nuevo, limpia loudness integrado, picos retenidos, historial y captura anterior; el estado DSP mutable se reinicia en el siguiente callback de audio.

## Límites conocidos

- El audio permanece en **pass-through**: el análisis lee la señal, no aplica EQ, dinámica, ganancia ni limitación.
- La entrada/salida declarada es estéreo. Mono y configuraciones multicanal no están soportados todavía.
- El filtro K-weighting se deriva mediante la transformación bilineal de la formulación ITU-R BS.1770; se han añadido pruebas de calibración EBU Tech 3341 y cuatro señales mínimas LRA de EBU Tech 3342. Esto es validación automatizada parcial, no certificación completa.
- Las bandas RMS no tienen un techo absoluto universal en dBFS. La guía muestra los niveles medidos, pero no inventa un recorte en dB sin una curva tonal de referencia válida.
- La curva de referencia y los avisos tonales están desactivados hasta incorporar una curva de referencia real. No se debe interpretar el RMS de una banda como exceso solo por su nivel absoluto.
- El aviso de riesgo mono se dispara por pérdida de suma mono superior a 6 dB; la correlación tiene su propio umbral configurable.
- La ventana histórica de Integrated y LRA está limitada a 60 minutos.
- La compilación correcta no demuestra por sí sola precisión metrológica ni pass-through bit-identical.

## Vistas

- `MINIMAL`: franja compacta con Loudness, picos, estéreo y niveles por bandas.
- `STANDARD`: paneles principales, guía de mastering y barra inferior de avisos/historial.
- `PRECISION`: paneles superiores, guía de mastering, avisos/historial y espectro FFT con modos L/R y M/S y Freeze.

## Arquitectura

- `Source/PluginProcessor.h/.cpp`: procesador VST3, pass-through y persistencia de estado.
- `Source/PluginEditor.h/.cpp`: editor redimensionable y conexión de datos DSP a la interfaz.
- `Source/Core/RealtimeMeterEngine.h/.cpp`: medición en tiempo real, FFT, bandas, vectorscopio, Crest Factor y True Peak.
- `Source/Core/LoudnessMeter.h/.cpp`: K-weighting, Momentary, Short-Term, Integrated y LRA.
- `Source/Core/AnalysisData.h`: estructuras de datos y estados de disponibilidad.
- `Source/Core/SessionState.h/.cpp`: vistas, objetivos, ajustes, alertas e historial.
- `Source/UI/Components/`: paneles de medición y controles.

## Compilación Windows VST3 x64

Requisitos: Visual Studio 2022, CMake 3.22+ y conexión a Internet para descargar JUCE 8.0.6 mediante CMake FetchContent.

El workflow `.github/workflows/windows.yml` compila las fuentes y genera el artefacto `CRAY-LDR-Master-Analyzer-VST3-Windows-x64`.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCRAY_BUILD_STANDALONE=OFF
cmake --build build --config Release --target CrayLdrMasterAnalyzer_VST3 --parallel
```

Salida esperada: `build/CrayLdrMasterAnalyzer_artefacts/Release/VST3/`.

## Validación pendiente antes de uso comercial como medidor de referencia

1. Comparar Integrated, Momentary y Short-Term contra un medidor EBU R128 / ITU-R BS.1770 y vectores oficiales a 44.1, 48, 88.2 y 96 kHz.
2. Comparar True Peak 4x con secuencias de inter-sample peak conocidas.
3. Ejecutar el conjunto completo de archivos EBU Loudness Test Set v5.0; los cuatro tonos mínimos Tech 3342 ya están incluidos como pruebas sintetizadas.
4. Calibrar FFT con senos bin-centred/off-bin, ruido rosa y blanco.
5. Probar silencio, dual-mono, hard-pan, polaridad invertida, cambios de sample rate, tamaños de bloque variables, reset y sesiones largas.
6. Confirmar pass-through bit-identical con null test y comprobar estabilidad en FL Studio 26 y Cubase 13.

**No tratar esta compilación como medidor certificado de mastering hasta superar esas pruebas.**
