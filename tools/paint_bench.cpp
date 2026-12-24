/* SPDX-License-Identifier: GPL-3.0-or-later
 * How long one picture takes while the seeds fly, drawn the way the system draws a window (Windows: Direct2D). */
#include "../src/PluginEditor.h"
#include <iostream>
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; PustekuchenProcessor p; p.setPlayConfigDetails(0, 2, 48000, 800); p.prepareToPlay(48000, 800);
    welcome::seen("PUSTEKUCHEN"); std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); auto &ed = dynamic_cast<PustekuchenEditor &>(*e);
    for (int w : { 1050, 1500, 2250 }) {
        e->setSize(w, w * 960 / 1500); ed.sharp(); juce::AudioBuffer<float> b(2, 800); juce::MidiBuffer m; m.addEvent(juce::MidiMessage::noteOn(1, 43, .95f), 0);
        juce::Image target(juce::Image::ARGB, w, e->getHeight(), true); const auto area = ed.panel.window.getBounds().transformedBy(ed.panel.getTransform());
        auto now = [] { return juce::Time::getMillisecondCounterHiRes(); }; double sum = 0, worst = 0; int n = 0;
        for (int i = 0; i < 300; i++) { p.processBlock(b, m); m.clear(); const double t0 = now(); ed.panel.tick(1.0f / 60);
            { juce::Graphics g(target); g.reduceClipRegion(area); e->paintEntireComponent(g, true); }
            (void)target.getPixelAt(area.getCentreX(), area.getCentreY());      /* (waits until it is really drawn) */
            const double t = now() - t0; if (i >= 180) { sum += t; worst = juce::jmax(worst, t); n++; } }
        std::cout << "window " << w << ": " << sum / n << " ms a picture, worst " << worst << ", " << ed.panel.window.flying() << " seeds" << std::endl;
        m.addEvent(juce::MidiMessage::noteOff(1, 43), 0); for (int i = 0; i < 700; i++) { p.processBlock(b, m); m.clear(); ed.panel.tick(1.0f / 60); }
    }
    return 0;
}
