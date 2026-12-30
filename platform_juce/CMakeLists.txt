cmake_minimum_required(VERSION 3.22)

if(NOT TARGET juce::juce_audio_utils)
  set(_miniacid_juce_local_dir "")
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    set(_miniacid_juce_local_dir "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
  elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE/CMakeLists.txt")
    set(_miniacid_juce_local_dir "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE")
  endif()

  if(_miniacid_juce_local_dir)
    add_subdirectory("${_miniacid_juce_local_dir}" JUCE)
  else()
    find_package(JUCE CONFIG REQUIRED)
  endif()
endif()

set(MINIACID_SHARED_SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/filter.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/mini_tb303.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/mini_drumvoices.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/tube_distortion.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/one_knob_compressor.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/transient_shaper.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/drum_reverb.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/dsp/miniacid_engine.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/midi/mini_midi.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/miniacid_display.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/help_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/help_dialog.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/tb303_params_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/waveform_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/pattern_edit_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/pattern_automation_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/drum_pattern_automation_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/drum_sequencer_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/song_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/pages/project_page.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/pattern_selection_bar.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/bank_selection_bar.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/label_component.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/label_option.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/combo_box.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/automation_lane_label.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/automation_lane_editor.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/drum_automation_lane_label.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/components/knob_component.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/audio/desktop_audio_recorder.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../scenes.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../json_evented.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/../src/ui/ui_core.cpp
)

juce_add_plugin(miniacid_juce
  VERSION 0.0.9
  COMPANY_NAME "MiniAcid"
  BUNDLE_ID com.miniacid.app
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  PLUGIN_MANUFACTURER_CODE MnAc
  PLUGIN_CODE MnA1
  FORMATS Standalone VST3
  PRODUCT_NAME "MiniAcid"
)

target_sources(miniacid_juce PRIVATE
  ${MINIACID_SHARED_SOURCES}
  ${CMAKE_CURRENT_SOURCE_DIR}/juce_display.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/scene_storage_juce.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/miniacid_processor.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/miniacid_editor.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/plugin_entry.cpp
)

target_include_directories(miniacid_juce PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/..
  ${CMAKE_CURRENT_SOURCE_DIR}/../src
)

target_compile_features(miniacid_juce PRIVATE cxx_std_17)

target_compile_definitions(miniacid_juce PRIVATE
  MINIACID_PLATFORM_JUCE=1
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING=1
)

target_link_libraries(miniacid_juce PRIVATE
  juce::juce_audio_utils
  juce::juce_dsp
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags
)

set_target_properties(miniacid_juce PROPERTIES
  CXX_EXTENSIONS OFF
)
