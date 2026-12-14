# CRAY LDR — MASTER ANALYZER

VST3 de análisis en tiempo real para mastering. El proyecto conecta mediciones DSP reales con una interfaz de tres vistas y mantiene el audio en pass-through.

## Estado actual

- Motor DSP conectado: loudness, Sample Peak, True Peak 4x, RMS, LRA, Crest Factor, PSR, FFT, análisis estéreo y vectorscopio.
- Interfaz sin generador sintético ni insignia DEMO.
- HOLD y Freeze funcionales; alertas configurables y persistentes.
- Compilación automatizada Windows x64 con JUCE 8.0.6 y tests DSP.
- **Pendiente:** validación independiente frente a vectores oficiales EBU/ITU y pruebas de pass-through/estabilidad en DAW. No se considera todavía un medidor certificado.

## Fuentes y documentación

- [Proyecto fuente y guía de compilación](CRAY_LDR_Master_Analyzer_v0.1.0_Phase1_Source/README.md)
- [Estado técnico DSP y validaciones pendientes](CRAY_LDR_Master_Analyzer_v0.1.0_Phase1_Source/DSP_IMPLEMENTATION_STATUS.md)
- [Workflow de compilación Windows VST3](.github/workflows/windows.yml)

El workflow compila directamente la carpeta de fuentes indicada arriba. El ZIP archivado en la raíz no es el input de compilación.

## Descargar el VST3

1. Abre [GitHub Actions](https://github.com/elcrayldr/masterrr-check/actions/workflows/windows.yml).
2. Entra en la última ejecución completada correctamente.
3. Descarga el artefacto **CRAY-LDR-Master-Analyzer-VST3-Windows-x64** en la sección *Artifacts*.
4. Extrae el ZIP y copia el bundle `.vst3` a la carpeta VST3 del sistema.

## Rama de desarrollo

La implementación activa está en `claude/full-dsp-implementation`. `main` y la rama original `feature/phase2-realtime-meter-core` se mantienen intactas.
