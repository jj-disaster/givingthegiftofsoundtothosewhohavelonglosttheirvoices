#==============================================================================
# WebAssembly / Emscripten build for the GivingTheGift granular synth.
#
# Uses the JUCE 5.4.7 browser port from Dreamtonics/juce_emscripten, which is
# the only JUCE fork with a working browser GUI backend. See README.md.
#
# Prerequisites:
#   * Emscripten SDK (em++ on PATH)
#   * python3 (for the binary-data generator)
#   * git (to fetch the JUCE fork on first build)
#==============================================================================

CXX      := em++
PYTHON   ?= python3

SRC_DIR   := ..
JUCE_DIR  ?= third_party/JUCE
BUILD_DIR ?= build
GEN_DIR   := $(BUILD_DIR)/gen
OBJ_DIR   := $(BUILD_DIR)/obj
TARGET    := $(BUILD_DIR)/GivingTheGift.html

MODULES := \
	juce_core juce_events juce_data_structures juce_graphics juce_gui_basics \
	juce_gui_extra juce_audio_basics juce_audio_devices juce_audio_formats \
	juce_audio_processors juce_audio_utils juce_dsp

MODULE_OBJS := $(addprefix $(OBJ_DIR)/,$(addsuffix .o,$(MODULES)))

APP_OBJS := \
	$(OBJ_DIR)/Main.o \
	$(OBJ_DIR)/PluginProcessor.o \
	$(OBJ_DIR)/PluginEditor.o \
	$(OBJ_DIR)/WaveformDisplay.o \
	$(OBJ_DIR)/VoiceBoxOverlay.o \
	$(OBJ_DIR)/BinaryData.o

AUDIO_FILES := $(SRC_DIR)/Audio/guitar.wav $(SRC_DIR)/Audio/sax.wav $(SRC_DIR)/Audio/horns.wav

#==============================================================================
# Compiler / linker flags
#==============================================================================
# `-include type_traits` works around JUCE 5.4.7 relying on a transitive include
# that modern libc++ no longer provides.
CXXFLAGS := \
	-std=c++14 -O2 -pthread \
	-include type_traits \
	-include "$(CURDIR)/JuceLibraryCode/AppConfig.h" \
	-I JuceLibraryCode -I compat -I "$(GEN_DIR)" -I "$(SRC_DIR)" -I "$(SRC_DIR)/Source" \
	-I "$(JUCE_DIR)/modules" \
	-DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DNDEBUG=1 \
	-DJUCE_USE_CURL=0 -DJUCE_WEB_BROWSER=0 -DJUCE_USE_FREETYPE=1 \
	-fexceptions -Wno-deprecated-declarations

EMCXXFLAGS := -sUSE_FREETYPE=1

LDFLAGS := \
	-fexceptions \
	-pthread \
	-sALLOW_MEMORY_GROWTH=1 \
	-sINITIAL_MEMORY=268435456 \
	-sSTACK_SIZE=5242880 \
	-sDEFAULT_PTHREAD_STACK_SIZE=5242880 \
	-sEXIT_RUNTIME=0 \
	-sUSE_FREETYPE=1 \
	-lopenal \
	-sEXPORTED_FUNCTIONS=_main,_juce_animationFrameCallback,_juce_mouseCallback,_juce_keyboardCallback,_juce_inputCallback \
	-sEXPORTED_RUNTIME_METHODS=cwrap,HEAPU8 \
	--shell-file "shell.html" \
	--preload-file "fonts/Lato-Regular.ttf@/usr/X11R6/lib/X11/fonts/Lato-Regular.ttf"

#==============================================================================
.PHONY: all clean juce serve

all: $(TARGET)

juce:
	@JUCE_EMSCRIPTEN_DIR="$(JUCE_DIR)" ./fetch_juce.sh

$(BUILD_DIR) $(OBJ_DIR) $(GEN_DIR):
	@mkdir -p "$@"

#------------------------------------------------------------------------------
# JUCE modules
#------------------------------------------------------------------------------
define MODULE_RULE
$(OBJ_DIR)/$(1).o: $(JUCE_DIR)/modules/$(1)/$(1).cpp | juce $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(EMCXXFLAGS) -c "$$<" -o "$$@"
endef

$(foreach module,$(MODULES),$(eval $(call MODULE_RULE,$(module))))

#------------------------------------------------------------------------------
# Application sources
#------------------------------------------------------------------------------
$(OBJ_DIR)/Main.o: Main.cpp $(GEN_DIR)/BinaryData.h | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(EMCXXFLAGS) -c "$<" -o "$@"

$(OBJ_DIR)/PluginProcessor.o: $(SRC_DIR)/Source/PluginProcessor.cpp $(GEN_DIR)/BinaryData.h | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(EMCXXFLAGS) -c "$<" -o "$@"

$(OBJ_DIR)/PluginEditor.o: $(SRC_DIR)/Source/PluginEditor.cpp $(GEN_DIR)/BinaryData.h | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(EMCXXFLAGS) -c "$<" -o "$@"

$(OBJ_DIR)/WaveformDisplay.o: $(SRC_DIR)/Source/WaveformDisplay.cpp $(GEN_DIR)/BinaryData.h | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(EMCXXFLAGS) -c "$<" -o "$@"

$(OBJ_DIR)/VoiceBoxOverlay.o: $(SRC_DIR)/Source/VoiceBoxOverlay.cpp $(GEN_DIR)/BinaryData.h | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(EMCXXFLAGS) -c "$<" -o "$@"

$(OBJ_DIR)/BinaryData.o: $(GEN_DIR)/BinaryData.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(EMCXXFLAGS) -c "$<" -o "$@"

$(GEN_DIR)/BinaryData.cpp $(GEN_DIR)/BinaryData.h: $(AUDIO_FILES) tools/embed_binary.py | $(GEN_DIR)
	$(PYTHON) tools/embed_binary.py "$(GEN_DIR)" $(AUDIO_FILES)

#------------------------------------------------------------------------------
# Link
#------------------------------------------------------------------------------
$(TARGET): $(MODULE_OBJS) $(APP_OBJS) $(GEN_DIR)/BinaryData.h shell.html fonts/Lato-Regular.ttf | $(BUILD_DIR)
	$(CXX) $(MODULE_OBJS) $(APP_OBJS) $(LDFLAGS) -o "$@"
	@echo ""
	@echo "Built $@"
	@echo "Run:  node serve.mjs $(BUILD_DIR)"
	@echo "Then open http://localhost:8080"

serve: $(TARGET)
	node serve.mjs $(BUILD_DIR)

clean:
	rm -rf "$(BUILD_DIR)"
