#pragma once
// Factory presets shipped inside the plugin. Logic lists them under the plug-in window's
// settings menu; the LOAD button in the interface lists them too.
namespace c8
{
struct FactoryPreset { const char* name; const char* xml; };

inline const FactoryPreset* factoryPresets (int& count)
{
    static const FactoryPreset presets[] = {
        // Matt's sequences from 11 Dec 2026: A 7sus2 / F maj9 / C maj / G maj, with keyboard edits
        { "Demo 1 - Test Sequence", R"NRX(<C8><PARAM id="channel" value="1.0"/><PARAM id="inversion" value="0.0"/><PARAM id="length" value="4.0"/><PARAM id="octave" value="3.0"/><PARAM id="velocity" value="100.0"/><PARAM id="voicing" value="0.0"/><SEQ><M i="0" div="1"/><M i="1" div="1"/><M i="2" div="1"/><M i="3" div="1"/><M i="4" div="1"/><M i="5" div="1"/><M i="6" div="1"/><M i="7" div="1"/><C i="0" root="9" mask="200000" add="8000000" rem="0" oct="0"/><C i="4" root="5" mask="80000000" add="80000000" rem="0" oct="0"/><C i="8" root="0" mask="1" add="1081200000" rem="0" oct="0"/><C i="12" root="7" mask="1" add="20220000" rem="0" oct="0"/></SEQ></C8>)NRX" },
        // the same progression with split bars: A in quarters, F in halves, C in quarters, G in halves
        { "Demo 2 - Rhythm Variation", R"NRX(<C8><PARAM id="channel" value="1.0"/><PARAM id="inversion" value="0.0"/><PARAM id="length" value="4.0"/><PARAM id="octave" value="3.0"/><PARAM id="velocity" value="100.0"/><PARAM id="voicing" value="0.0"/><SEQ><M i="0" div="4"/><M i="1" div="2"/><M i="2" div="4"/><M i="3" div="2"/><M i="4" div="1"/><M i="5" div="1"/><M i="6" div="1"/><M i="7" div="1"/><C i="0" root="9" mask="200000" add="8000000" rem="0" oct="0"/><C i="1" root="9" mask="200000" add="8000000" rem="0" oct="0"/><C i="2" root="9" mask="200000" add="8000000" rem="0" oct="0"/><C i="3" root="9" mask="200000" add="8000000" rem="0" oct="0"/><C i="4" root="5" mask="80000000" add="80000000" rem="0" oct="0"/><C i="6" root="5" mask="80000000" add="80000000" rem="0" oct="0"/><C i="8" root="0" mask="1" add="1081200000" rem="0" oct="0"/><C i="9" root="0" mask="1" add="1081200000" rem="0" oct="0"/><C i="10" root="0" mask="1" add="1081200000" rem="0" oct="0"/><C i="11" root="0" mask="1" add="11081200000" rem="0" oct="0"/><C i="12" root="7" mask="1" add="a0220000" rem="0" oct="0"/><C i="14" root="7" mask="1" add="90220000" rem="0" oct="0"/></SEQ></C8>)NRX" },
    };
    count = (int) (sizeof (presets) / sizeof (presets[0]));
    return presets;
}
} // namespace c8
