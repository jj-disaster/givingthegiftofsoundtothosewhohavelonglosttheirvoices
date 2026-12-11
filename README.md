# givingthegiftofsoundtothosewhohavelonglosttheirvoices
GivingTheGift (abbreviated for readability) is a strange granulator plugin built on [JUCE](https://github.com/juce-framework/JUCE). 
At its core, its a granular plugin driven by bounds, with positions and sizes instead of midi, enabling the exploration of an audio file in some kind of multidimensional manner. [Plugin Showcase](https://youtu.be/VWrKm72e_JA)

<p align="center">
  <img src="assets/screenshot.png" alt="GivingTheGift interface" width="800">
</p>

## Philosophy
By giving these unspoken for digital constructs the ability to make sound, and thus giving them some kind of external, nonintrinsic meaning, 
we reconcile with our emotional connection to more abstract digital concepts. This "plugin" is not truly designed to be a plugin; it builds to .vst3 yes,
but its functionality as an audio plugin more or less ends there.
It functions closer to an interactive art piece, a complete whole to be observed and interacted with, not to be used as 
a tool for musical creation. This piece is a part of my own reckoning with music and more specifically song-writing as an artistic act, 
attempting to aid me in reframing the way I think about making 'sound art'. 

From a design perspective, I'm attracted to simplistic aesthetics, and alternatives modes of designing plugins. I'm attracted to the lack of UI elements, simple boxes, and bnw waveform display. 
This stepping away from the knobs, sliders, and buttons is a critical part of the design process of this piece. 
I'm also interested in the most pure translation of artistic concept to art form, so there is no additional audio processing that occurs, each granular engine writes audio straight from the sample audio buffer to the output buffer.
Not every parameter needs to be modified, or even engaged with at once, and the interaction design is a critical part of building *interactive* art (:p).
Although this project was not designed to be shown at some kind of interactive art open call (not nearly novel enough imo), I think its primary function is as a personal interface.
It shifts the way that you think about audio, and I also think it sounds really pretty. 
I've had a lot of fun messing around with it, creating different sonic landscapes by selecting different timbres from the input sample.

As a note on the use of multidimensional vs two-dimensional, I have ideas on shifting this project to 3d. 
In some earlier versions of this project, I had implemented a 3d system, but decided to take the design process slower and stick to feeling very confident and intentional about each aspect of the plugin, rather than jumping to novel goals early on, and missing out on the opportunity to design something that feels very connected to my artistic practice.

#### ON AI
I wrote the code myself. I used Deepseek v4.1 Flash to help me understand some of the juce and c++ concepts, and to debug some issues. I also used it to help me configure CMake, and some Git stuff (#larp).
I'm still very personally conflicted around using LLM's inside my work as a creative technologist in any capacity.

#### Special Thanks To:
- **Mike Mulshine**, and his Audio Plugin Development class at Calarts, who provided me guidance and wisdom while going through the devlopment process, especially in relation to the interface, and the narrowing of the project goals
- **Ilai Gilbert**, who helped distill and clarify my ideas around the interaction translation, in particular around the Y relation to the sample
## Technical Note
- Built on JUCE, an open-source c++ library for managing realtime digital signal processing (dsp) 
and making audio plugins that can be opened inside of digital audio workstations (DAW's)
- This is my first time making any kind of audio plugin (I'm kind of fucking stupid)

## Requirements
- CMake 3.24+
- A C++20 compiler
- JUCE 8.0.15. (cmake will grab this for u <3)

## Setup
```bash
# clone
git clone https://github.com/jj-disaster/givingthegiftofsoundtothosewhohavelonglosttheirvoices.git

# configure the project and download JUCE
cmake -S . -B build

#OR 

# use this with a dir to juce if you don't wanna install a copy of it
cmake -S . -B build -DJUCE_DIR="DIRECTORYTOJUCE"

# run the build
cmake --build build --config Release
# builds to build/GivingTheGift_artefacts/...
#add -DCOPY_PLUGIN_AFTER_BUILD=ON to make it copy to your system plugin folder
# add -DVST3_COPY_DIR="DIRHERE" to add a custom path
```

## Running
- I build it in C-Lion, idk how to use it in other IDE's/Compilers really
- If you don't have a DAW, or other vst host readily available, 
you can compile to a standalone and just run it as an application
- You can also run it from CLion.
  - to do this, cmake-> reload cmake project
  - select standalone or ALL, and press the arrow. 
  - it should just open :)
- you can of course do it without CLion, this is just for friends that are using it

## Web demo (WebAssembly)
The plugin can also be compiled as a standalone WebAssembly app that runs the real editor in the browser via Emscripten. See [`wasm/README.md`](wasm/README.md) for details.

```bash
cd wasm
./fetch_juce.sh     # fetch the JUCE 5.4.7 browser port + compatibility patches
make                # requires an activated Emscripten SDK
node serve.mjs      # serve with the COOP/COEP headers pthreads needs
# open http://127.0.0.1:8080 and click once to enable audio
```

The web target uses the [Dreamtonics JUCE Emscripten port](https://github.com/Dreamtonics/juce_emscripten) because it implements a browser GUI backend. The [anthem-audio `juce-with-wasm-subset`](https://github.com/anthem-audio/juce-with-wasm-subset) fork was also evaluated, but it is headless (no `ComponentPeer`/font backend), so it cannot render this plugin's interface. The desktop JUCE 8 build is unchanged.

## How to use
- Selections make the noise
- To create a new selection (max 16), click and drag on the plugin anywhere outside of a selection
- Click on a selection to move it, and click on the edges to resize it
- Shift + click on a selection to delete it

## How it works
- Each selection is an individual [granular](https://en.wikipedia.org/wiki/Granular_synthesis) engine, spawning individual little grains of the base audio sample
- The bounds of the selection are both translated very visually.
- the x position selects where grains from the sample are grabbed, and the x bounds shows the area that the engine will randomly select from
- the y position is a little bit more complicated, it grabs from the verticality of the waveform
- the y bounds looks at the loudness of the waveform, and if theres a part of the waveform that is inside of that volume selection, it will play the grain. The plugin searches a couple times within the x bounds to find any parts of the sample that would fit the y bounds

### Example of Y Bounds

<p align="center">
  <img src="assets/yBoundsExample1.png" alt="GivingTheGift interface" width="800">
</p>
No grains will spawn, as the waveform does not fall inside of the y bounds of the selection.


<p align="center">
  <img src="assets/yBoundsExample2.png" alt="GivingTheGift interface" width="800">
</p>
The audio output from this selection will be thin, because it's attempting to only grab from a couple valid spots where the waveform falls inside of the selection, grabbing only the loudest parts of that section of the sample


<p align="center">
  <img src="assets/yBoundsExample3.png" alt="GivingTheGift interface" width="800">
</p>
The selection just grabs any sample start position within its x bounds, because the y bounds include the entire waveform.
<p align="center">
  <img src="assets/yBoundsExample4.png" alt="GivingTheGift interface" width="800">
</p>
This example only grabs the quietest parts of the sample, missing sharp transients, note attacks, and grabbing more body, resonance and breath. 
This is one of my favorite parts about building this strange approach to granular synthesis, is the shift in volume is not just a volume change, it's a timbral change as well. 

Try making a box, then resize it to see how the texture of the audio shifts! 
Try making a tall and narrow selection box, and move it to different parts of the sample to hear how the harmonic information shifts.

## Feature List
- up to 16 granular engines, which all produce small grains of audio based on the bounds of a corresponding multidimensional selection.
- loudness and position selection based on selection bounds
- entirely graphical interface, lacking any traditional form of knob/slider/button/menu

## Technical notes
The y bounds selection algo is grabbing from a seperate [RMS](https://en.wikipedia.org/wiki/Root_mean_square) (loudness measurement) buffer. It's technically not the most honest way of doing it, 
and a process to include both rms and a proper waveform sampling process is in the works. One of the main issues with just a sample based approach is that, although more visually honest, it does not give the same kind of auditory response, which is of course a large design consideration.
