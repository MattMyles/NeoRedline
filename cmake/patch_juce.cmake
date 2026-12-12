# Small, idempotent patch to JUCE 8.0.4's AUv2 wrapper: also ask the host for its
# recording state (HostCallback_GetTransportState2), so AudioPlayHead::PositionInfo
# reports isRecording in Logic. JUCE's AUv3/VST3 wrappers already do this.
# Usage: cmake -DNEO_JUCE_DIR=<path to JUCE> -P patch_juce.cmake  (or include() with NEO_JUCE_DIR set)
set (_f "${NEO_JUCE_DIR}/modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm")
if (NOT EXISTS "${_f}")
    message (WARNING "NEO: JUCE AU wrapper not found at ${_f}; recording detection disabled")
    return()
endif()
file (READ "${_f}" _src)
string (FIND "${_src}" "NEO_REDLINE_RECORDING_PATCH" _done)
if (NOT _done EQUAL -1)
    return()
endif()
set (_anchor "                info.setLoopPoints (LoopPoints { outCycleStartBeat, outCycleEndBeat });")
string (FIND "${_src}" "${_anchor}" _at)
if (_at EQUAL -1)
    message (WARNING "NEO: JUCE AU wrapper changed; recording detection patch not applied")
    return()
endif()
set (_add "${_anchor}
                {   // NEO_REDLINE_RECORDING_PATCH: report the host's recording state
                    auto& cbInfo = audioUnit.GetHostCallbackInfo();
                    if (cbInfo.transportStateProc2 != nullptr)
                    {
                        Boolean p2 = false, rec = false, chg = false, cyc = false;
                        Float64 smp = 0, cs = 0, ce = 0;
                        if ((*cbInfo.transportStateProc2) (cbInfo.hostUserData, &p2, &rec, &chg, &smp, &cyc, &cs, &ce) == noErr)
                            info.setIsRecording (rec != 0);
                    }
                }")
string (REPLACE "${_anchor}" "${_add}" _src "${_src}")
file (WRITE "${_f}" "${_src}")
message (STATUS "NEO: patched JUCE AU wrapper to report recording state")
