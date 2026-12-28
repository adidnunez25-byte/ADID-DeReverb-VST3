# ADID DEREVERB — VST3 / Standalone (Windows + REAPER)

Plugin de eliminación de reverberación en tiempo real diseñado para grabaciones en **home studio sin tratamiento acústico**, con doble modo optimizado para **voces** y **acordeones / instrumentos**.

## Controles principales

| Control | Función |
| :--- | :--- |
| **DEREVERB** (`0–100%`) | Cantidad de reverberación y cola de cuarto eliminada en tiempo real (análisis espectral STFT). |
| **Botón central (`VOICE` / `INST`)** | Cambia al instante entre modo **Voz / Diálogo** (limpieza más firme de reflexiones de cuarto) y modo **Acordeón / Instrumentos** (conserva mejor el cuerpo y los armónicos naturales del fuelle y las lengüetas). |
| **FOCUS** (`0–100%`) | Velocidad de seguimiento y recorte de la cola del cuarto. Valores bajos suenan más naturales; valores altos secan más la sala. |
| **Barra inferior** | Muestra la latencia real (`LATENCY 1024 SMP · 21.3 MS`), la reducción de ganancia en vivo (`GR dB`) y la frecuencia de muestreo del proyecto en REAPER (`44.1 / 48.0 KHZ`). |

## Instalación en Windows (REAPER)

1. Copia la carpeta **`ADID DEREVERB.vst3`** en:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
2. Abre **REAPER** → `Options` → `Preferences` → `Plug-ins` → `VST` → pulsa **`Re-scan`**.
3. En la pista de tu voz o acordeón, haz clic en `FX` y busca **`ADID DEREVERB`** (`Adid Nunez Custom DSP`).

## Compilación automática (GitHub Actions)

Este repositorio incluye el flujo [.github/workflows/build-vst3.yml](.github/workflows/build-vst3.yml) que descarga **JUCE 8.0.4** automáticamente y genera **`ADID-DEREVERB-Windows-VST3.zip`** con el `.vst3` y la app `.exe` lista para descargar.
