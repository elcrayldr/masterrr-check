#include "PluginEditor.h"

namespace CrayLdr
{
    CrayLdrMasterAnalyzerEditor::CrayLdrMasterAnalyzerEditor(CrayLdrMasterAnalyzerProcessor& processorRef)
        : AudioProcessorEditor(&processorRef),
          processor(processorRef),
          headerBar({
              [this](ViewMode mode) { applyViewMode(mode, true); },
              [this](int idx)       { processor.getSessionState().applyPreset(idx); syncAllComponents(); },
              [this](int delta)     { processor.getSessionState().stepPreset(delta); syncAllComponents(); },
              [this]                { auto& s = processor.getSessionState(); s.setHoldEnabled(!s.isHoldEnabled()); syncAllComponents(); },
              [this]                { auto& s = processor.getSessionState(); s.setMonoCheckEnabled(!s.isMonoCheckEnabled()); syncAllComponents(); },
              [this]                { auto& s = processor.getSessionState(); s.setReferenceVisible(!s.isReferenceVisible()); syncAllComponents(); },
              [this]                { auto& s = processor.getSessionState(); s.setSettingsOpen(!s.isSettingsOpen()); syncAllComponents(); },
              [this]                { processor.resetAnalysis(); syncAllComponents(); }
          }),
          spectrumPanel({
              [this](SpectrumMode m) { processor.getSessionState().setSpectrumMode(m); syncAllComponents(); },
              [this]                 { auto& s = processor.getSessionState(); s.setSpectrumFrozen(!s.isSpectrumFrozen()); syncAllComponents(); }
          }),
          alertsBar({
              [this] { auto& s = processor.getSessionState(); s.setHistoryOpen(!s.isHistoryOpen()); resized(); repaint(); syncAllComponents(); }
          }),
          settingsOverlay({
              [this] { syncAllComponents(); },
              [this] { processor.getSessionState().setSettingsOpen(false); syncAllComponents(); }
          })
    {
        setLookAndFeel(&lookAndFeel);
        addAndMakeVisible(headerBar);
        addAndMakeVisible(loudnessPanel);
        addAndMakeVisible(peaksPanel);
        addAndMakeVisible(stereoPanel);
        addAndMakeVisible(tonalPanel);
        addAndMakeVisible(spectrumPanel);
        addAndMakeVisible(alertsBar);
        addChildComponent(settingsOverlay);
        setResizable(true, true);
        setResizeLimits(960, 220, 2200, 1280);
        lastTickTime = juce::Time::getMillisecondCounterHiRes() * 0.001;
        processor.getDemoGenerator().advance(0.05, processor.getSessionState());
        applyViewMode(processor.getSessionState().getViewMode(), true);
        startTimerHz(30);
    }

    CrayLdrMasterAnalyzerEditor::~CrayLdrMasterAnalyzerEditor()
    {
        stopTimer();
        setLookAndFeel(nullptr);
    }

    void CrayLdrMasterAnalyzerEditor::applyViewMode(ViewMode mode, bool resizeWindow)
    {
        processor.getSessionState().setViewMode(mode);
        if (resizeWindow)
        {
            switch (mode)
            {
                case ViewMode::Minimal:   setResizeLimits(980, 210, 2200, 360); setSize(1400, 240); break;
                case ViewMode::Standard:  setResizeLimits(1040, 360, 2200, 720); setSize(1440, 460); break;
                case ViewMode::Precision: setResizeLimits(1080, 620, 2200, 1280); setSize(1600, 900); break;
            }
        }
        spectrumPanel.setVisible(mode == ViewMode::Precision);
        resized();
        syncAllComponents();
    }

    void CrayLdrMasterAnalyzerEditor::syncAllComponents()
    {
        auto& state = processor.getSessionState();
        auto snap = processor.getLatestSnapshot();
        const auto realtime = processor.getRealtimeMeterSnapshot();
        const auto mode = state.getViewMode();

        // Phase 2 partial live feed. Remaining demo-only fields stay explicitly unavailable.
        snap.alerts.clear();
        if (realtime.hasData)
        {
            snap.peaks.samplePeakL = realtime.samplePeakLDb;
            snap.peaks.samplePeakR = realtime.samplePeakRDb;
            snap.peaks.samplePeakMax = juce::jmax(realtime.samplePeakLDb, realtime.samplePeakRDb);
            snap.peaks.peakHoldL = realtime.peakHoldLDb;
            snap.peaks.peakHoldR = realtime.peakHoldRDb;
            snap.peaks.clipCount = static_cast<int>(juce::jmin<std::uint64_t>(realtime.clipEvents, 2147483647u));
            snap.peaks.isClipping = realtime.clipEvents > 0;
            snap.peaks.truePeakL = realtime.truePeakLDb;
            snap.peaks.truePeakR = realtime.truePeakRDb;
            snap.peaks.truePeakMax = juce::jmax(realtime.truePeakLDb, realtime.truePeakRDb);
            snap.peaks.truePeakHoldMax = juce::jmax(realtime.truePeakHoldLDb, realtime.truePeakHoldRDb);
            snap.peaks.hasValidData = true;
            snap.peaks.hasTruePeakData = true;
            snap.loudness.rmsDb = realtime.rmsStereoDb;
            snap.loudness.integratedLufs = realtime.loudness.integratedLufs;
            snap.loudness.shortTermLufs = realtime.loudness.shortTermLufs;
            snap.loudness.momentaryLufs = realtime.loudness.momentaryLufs;
            snap.loudness.loudnessRangeLu = realtime.loudness.loudnessRangeLu;
            snap.loudness.hasLraData = realtime.loudness.hasLra;
            snap.loudness.crestFactorDb = juce::jmax(realtime.samplePeakLDb, realtime.samplePeakRDb) - realtime.rmsStereoDb;
            snap.loudness.hasCrestFactorData = realtime.hasData && realtime.rmsStereoDb > -99.9f;
            snap.loudness.psrDb = juce::jmax(realtime.truePeakLDb, realtime.truePeakRDb) - realtime.loudness.shortTermLufs;
            snap.loudness.hasPsrData = realtime.hasData && realtime.loudness.hasShortTerm
                && realtime.loudness.shortTermLufs > -70.0f
                && juce::jmax(realtime.truePeakLDb, realtime.truePeakRDb) > -70.0f;
            snap.loudness.hasIntegratedLufsData = realtime.loudness.hasIntegrated;
            snap.loudness.hasShortTermLufsData = realtime.loudness.hasShortTerm;
            snap.loudness.hasMomentaryLufsData = realtime.loudness.hasMomentary;
            snap.loudness.hasLufsData = realtime.loudness.hasIntegrated
                                     || realtime.loudness.hasShortTerm
                                     || realtime.loudness.hasMomentary;
            snap.loudness.hasRmsData = true;
            snap.loudness.hasValidData = false;
            snap.stereo.correlation = realtime.correlation;
            snap.stereo.balanceDb = realtime.balanceDb;
            snap.stereo.widthPercent = realtime.widthPercent;
            snap.stereo.monoLossDb = realtime.monoLossDb;
            snap.stereo.monoCompatible = realtime.correlation >= 0.0f;
            snap.stereo.vectorPoints.clear();
            if (realtime.vectorPointsCount > 1)
            {
                snap.stereo.vectorPoints.resize(static_cast<std::size_t>(realtime.vectorPointsCount));
                for (int i = 0; i < realtime.vectorPointsCount; ++i)
                    snap.stereo.vectorPoints[static_cast<std::size_t>(i)] = {
                        realtime.vectorscopeX[static_cast<std::size_t>(i)],
                        realtime.vectorscopeY[static_cast<std::size_t>(i)]
                    };
            }
            snap.stereo.bandStereo = realtime.bandStereo;
            snap.stereo.hasBandData = realtime.hasBandData;
            snap.stereo.hasValidData = true;
            snap.tonal.hasValidData = realtime.hasBandData;
            snap.tonal.hasLevelData = realtime.hasBandData;
            snap.tonal.diagnosticBanner = realtime.hasBandData ? "RMS POR BANDAS · dBFS" : "ESPERANDO FFT";
            static const char* tonalNames[4] = { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" };
            static const char* tonalRanges[4] = { "20–120 Hz", "120 Hz–2 kHz", "2–7.5 kHz", "7.5–20 kHz" };
            for (std::size_t band = 0; band < 4; ++band)
            {
                snap.tonal.bands[band].name = tonalNames[band];
                snap.tonal.bands[band].freqRange = tonalRanges[band];
                snap.tonal.bands[band].levelDbfs = realtime.tonalBandDbfs[band];
                snap.tonal.bands[band].status = realtime.hasBandData ? AlertSeverity::Ok : AlertSeverity::NoData;
            }
            snap.spectrum.liveDbLR = realtime.spectrumLrDb;
            snap.spectrum.liveDbMid = realtime.spectrumMidDb;
            snap.spectrum.liveDbSide = realtime.spectrumSideDb;
            snap.spectrum.hasValidData = realtime.hasSpectrumData;

            // Build alerts exclusively from live measurements; never inherit demo alerts.
            const float truePeakMax = juce::jmax(realtime.truePeakLDb, realtime.truePeakRDb);
            if (realtime.clipEvents > 0)
                snap.alerts.push_back({ "CLIP", "CLIPPING", "Se han detectado muestras por encima de -0.01 dBFS.", AlertSeverity::Error });
            if (truePeakMax >= state.getActiveTarget().truePeakLimitDb)
                snap.alerts.push_back({ "TRUE_PEAK", "TRUE PEAK", "Se ha superado el límite de dBTP configurado.", AlertSeverity::Error });
            if (realtime.correlation < 0.0f)
                snap.alerts.push_back({ "CORRELATION", "CORRELACIÓN", "La correlación negativa indica riesgo de cancelación mono.", AlertSeverity::Warning });
            if (realtime.loudness.hasShortTerm
                && std::abs(realtime.loudness.shortTermLufs - state.getActiveTarget().targetLufs)
                    > state.getActiveTarget().lufsToleranceLu)
                snap.alerts.push_back({ "LOUDNESS", "LOUDNESS", "El Short-Term está fuera de la tolerancia configurada.", AlertSeverity::Warning });
        }

        // Hide modules that still contain demo-only values instead of presenting them as measurements.
        if (!realtime.hasData)
        {
            snap.loudness.hasValidData = false;
            snap.loudness.hasLufsData = false;
            snap.loudness.hasIntegratedLufsData = false;
            snap.loudness.hasShortTermLufsData = false;
            snap.loudness.hasMomentaryLufsData = false;
            snap.loudness.hasRmsData = false;
            snap.loudness.hasLraData = false;
            snap.loudness.hasCrestFactorData = false;
            snap.loudness.hasPsrData = false;
        }
        snap.peaks.hasValidData = realtime.hasData;
        snap.peaks.hasTruePeakData = realtime.hasData;
        snap.stereo.hasValidData = realtime.hasData;
        snap.stereo.hasBandData = realtime.hasBandData;
        if (!realtime.hasData) snap.stereo.vectorPoints.clear();
        snap.tonal.hasValidData = realtime.hasBandData;
        snap.tonal.hasLevelData = realtime.hasBandData;
        if (!realtime.hasBandData)
        {
            snap.tonal.diagnosticBanner = "ESPERANDO SEÑAL";
            for (auto& band : snap.tonal.bands)
            {
                band.status = AlertSeverity::NoData;
                band.levelDbfs = -100.0f;
            }
        }
        snap.spectrum.hasValidData = realtime.hasSpectrumData;
        if (!realtime.hasSpectrumData)
        {
            snap.spectrum.liveDbLR.fill(-100.0f);
            snap.spectrum.liveDbMid.fill(-100.0f);
            snap.spectrum.liveDbSide.fill(-100.0f);
        }

        headerBar.syncFromState(state, snap.isSimulated);
        loudnessPanel.setData(snap.loudness, state.getActiveTarget(), mode);
        peaksPanel.setData(snap.peaks, state.getActiveTarget(), mode);
        stereoPanel.setData(snap.stereo, state.isMonoCheckEnabled(), mode);
        tonalPanel.setData(snap.tonal, mode);
        spectrumPanel.setData(snap.spectrum, state.getSpectrumMode(), false, state.isSpectrumFrozen());
        alertsBar.setData(snap.alerts, state.isHistoryOpen());
        settingsOverlay.setVisible(state.isSettingsOpen());
        settingsOverlay.syncFromState(state, &state);
        if (state.isSettingsOpen())
            settingsOverlay.toFront(true);
    }

    void CrayLdrMasterAnalyzerEditor::timerCallback()
    {
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        const double dt = juce::jlimit(0.005, 0.1, now - lastTickTime);
        lastTickTime = now;
        processor.getDemoGenerator().advance(dt, processor.getSessionState());
        syncAllComponents();
    }

    void CrayLdrMasterAnalyzerEditor::paint(juce::Graphics& g)
    {
        g.fillAll(Palette::bgGeneral);
        const auto mode = processor.getSessionState().getViewMode();
        if (mode == ViewMode::Minimal)
        {
            auto strip = loudnessPanel.getBounds().getUnion(tonalPanel.getBounds()).toFloat();
            CrayLookAndFeel::drawPanelCard(g, strip, true, 6.0f);
            g.setColour(Palette::separator);
            g.fillRect(peaksPanel.getX(), static_cast<int>(strip.getY() + 12), 1, static_cast<int>(strip.getHeight() - 24));
            g.fillRect(stereoPanel.getX(), static_cast<int>(strip.getY() + 12), 1, static_cast<int>(strip.getHeight() - 24));
            g.fillRect(tonalPanel.getX(), static_cast<int>(strip.getY() + 12), 1, static_cast<int>(strip.getHeight() - 24));
        }
        if (processor.getSessionState().isHistoryOpen() && !historyDrawerBounds.isEmpty())
        {
            CrayLookAndFeel::drawPanelCard(g, historyDrawerBounds.toFloat(), false, 6.0f);
            auto inner = historyDrawerBounds.reduced(14, 10);
            CrayLookAndFeel::drawPanelTitle(g, inner.removeFromTop(18), "HISTORIAL DE LECTURAS");
            g.setFont(CrayLookAndFeel::makeFont(10.0f, false, true));
            g.setColour(Palette::textSecondary);
            const auto realtime = processor.getRealtimeMeterSnapshot();
            const auto loudness = realtime.loudness;
            g.drawText("LUFS I: " + (loudness.hasIntegrated ? juce::String(loudness.integratedLufs, 1) : juce::String("--.-"))
                       + "  |  TP MAX: " + juce::String(juce::jmax(realtime.truePeakHoldLDb, realtime.truePeakHoldRDb), 1) + " dBTP"
                       + "  |  CORR: " + juce::String(realtime.correlation, 2)
                       + "  |  CLIPS: " + juce::String(static_cast<juce::int64>(realtime.clipEvents)),
                       inner, juce::Justification::centredLeft);
        }
    }

    void CrayLdrMasterAnalyzerEditor::resized()
    {
        auto area = getLocalBounds().reduced(10);
        const int gap = 8;
        const auto mode = processor.getSessionState().getViewMode();
        headerBar.setBounds(area.removeFromTop(44));
        area.removeFromTop(gap);

        if (mode == ViewMode::Minimal)
        {
            auto alertsArea = area.removeFromBottom(32);
            area.removeFromBottom(gap);
            const int w = area.getWidth();
            const int w1 = static_cast<int>(w * 0.27f);
            const int w2 = static_cast<int>(w * 0.24f);
            const int w3 = static_cast<int>(w * 0.24f);
            const int w4 = w - w1 - w2 - w3;
            loudnessPanel.setBounds(area.removeFromLeft(w1));
            peaksPanel.setBounds(area.removeFromLeft(w2));
            stereoPanel.setBounds(area.removeFromLeft(w3));
            tonalPanel.setBounds(area.removeFromLeft(w4));
            alertsBar.setBounds(alertsArea);
            historyDrawerBounds = {};
        }
        else if (mode == ViewMode::Standard)
        {
            auto alertsArea = area.removeFromBottom(36);
            area.removeFromBottom(gap);
            if (processor.getSessionState().isHistoryOpen())
            {
                historyDrawerBounds = area.removeFromBottom(58);
                area.removeFromBottom(gap);
            }
            else historyDrawerBounds = {};

            const int totalW = area.getWidth() - gap * 3;
            const int w1 = static_cast<int>(totalW * 0.23f);
            const int w2 = static_cast<int>(totalW * 0.21f);
            const int w3 = static_cast<int>(totalW * 0.26f);
            const int w4 = totalW - w1 - w2 - w3;
            loudnessPanel.setBounds(area.removeFromLeft(w1)); area.removeFromLeft(gap);
            peaksPanel.setBounds(area.removeFromLeft(w2)); area.removeFromLeft(gap);
            stereoPanel.setBounds(area.removeFromLeft(w3)); area.removeFromLeft(gap);
            tonalPanel.setBounds(area.removeFromLeft(w4));
            alertsBar.setBounds(alertsArea);
        }
        else
        {
            const int topRowH = juce::jlimit(250, 340, static_cast<int>(area.getHeight() * 0.37f));
            auto topRow = area.removeFromTop(topRowH);
            area.removeFromTop(gap);
            auto alertsArea = area.removeFromTop(36);
            area.removeFromTop(gap);
            if (processor.getSessionState().isHistoryOpen())
            {
                historyDrawerBounds = area.removeFromTop(58);
                area.removeFromTop(gap);
            }
            else historyDrawerBounds = {};

            const int totalW = topRow.getWidth() - gap * 3;
            const int w1 = static_cast<int>(totalW * 0.23f);
            const int w2 = static_cast<int>(totalW * 0.21f);
            const int w3 = static_cast<int>(totalW * 0.26f);
            const int w4 = totalW - w1 - w2 - w3;
            loudnessPanel.setBounds(topRow.removeFromLeft(w1)); topRow.removeFromLeft(gap);
            peaksPanel.setBounds(topRow.removeFromLeft(w2)); topRow.removeFromLeft(gap);
            stereoPanel.setBounds(topRow.removeFromLeft(w3)); topRow.removeFromLeft(gap);
            tonalPanel.setBounds(topRow.removeFromLeft(w4));
            alertsBar.setBounds(alertsArea);
            spectrumPanel.setBounds(area);
        }
        settingsOverlay.setBounds(getLocalBounds());
    }
} // namespace CrayLdr
