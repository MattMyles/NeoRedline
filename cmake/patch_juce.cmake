# Prefer the AUv2 host transport callback that includes recording state.
# Fall back to the legacy callback for hosts that don't implement it.
# Usage: cmake -DNEO_JUCE_DIR=<path to JUCE> -P patch_juce.cmake  (or include() with NEO_JUCE_DIR set)
set (_f "${NEO_JUCE_DIR}/modules/juce_audio_plugin_client/juce_audio_plugin_client_AU_1.mm")
if (NOT EXISTS "${_f}")
    message (WARNING "NEO: JUCE AU wrapper not found at ${_f}; recording detection disabled")
    return()
endif()
file (READ "${_f}" _src)
string (FIND "${_src}" "NEO_REDLINE_TRANSPORT_V2" _done)
if (NOT _done EQUAL -1)
    return()
endif()
# Remove the previous patch when reusing a local JUCE checkout.
set (_old [=[
                {   // NEO_REDLINE_RECORDING_PATCH: report the host's recording state
                    auto& cbInfo = audioUnit.GetHostCallbackInfo();
                    if (cbInfo.transportStateProc2 != nullptr)
                    {
                        Boolean p2 = false, rec = false, chg = false, cyc = false;
                        Float64 smp = 0, cs = 0, ce = 0;
                        if ((*cbInfo.transportStateProc2) (cbInfo.hostUserData, &p2, &rec, &chg, &smp, &cyc, &cs, &ce) == noErr)
                            info.setIsRecording (rec != 0);
                    }
                }
]=])
string (REPLACE "${_old}" "" _src "${_src}")

set (_anchor [=[
            if (audioUnit.CallHostTransportState (&playing,
                                                  &playchanged,
                                                  &outCurrentSampleInTimeLine,
                                                  &looping,
                                                  &outCycleStartBeat,
                                                  &outCycleEndBeat) == noErr)
]=])
string (FIND "${_src}" "${_anchor}" _at)
if (_at EQUAL -1)
    message (WARNING "NEO: JUCE AU wrapper changed; recording detection patch not applied")
    return()
endif()
set (_add [=[
            // NEO_REDLINE_TRANSPORT_V2: use the complete transport state when available.
            const auto& host = audioUnit.GetHostCallbackInfo();
            Boolean recording = false;
            const bool gotTransport2 = host.transportStateProc2 != nullptr
                && host.transportStateProc2 (host.hostUserData, &playing, &recording, &playchanged,
                                            &outCurrentSampleInTimeLine, &looping, &outCycleStartBeat, &outCycleEndBeat) == noErr;
            if (gotTransport2)
                info.setIsRecording (recording != 0);

            if (gotTransport2 || audioUnit.CallHostTransportState (&playing, &playchanged,
                                                                   &outCurrentSampleInTimeLine, &looping,
                                                                   &outCycleStartBeat, &outCycleEndBeat) == noErr)
]=])
string (REPLACE "${_anchor}" "${_add}" _src "${_src}")
file (WRITE "${_f}" "${_src}")
message (STATUS "NEO: patched JUCE AU wrapper to report recording state")
