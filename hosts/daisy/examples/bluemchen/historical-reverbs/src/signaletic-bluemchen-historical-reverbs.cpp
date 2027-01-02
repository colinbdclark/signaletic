#include <libsignaletic.h>
#include "../../../../include/kxmx-bluemchen-device.hpp"
#include "../include/reverb-schroeder-1961.h"
#include "../include/reverb-schroeder-1962.h"
#include "../include/reverb-dodge-jerse.h"
#include "../include/reverb-chowning-1972.h"
#include "../include/reverb-jcrev.h"
#include "../include/reverb-moorer-1979.h"
#include "../include/reverb-selector.h"
#include "../include/reverb-controls.h"

#define SAMPLERATE 96000
#define BLOCK_SIZE 96
#define DELAY_LINE_HEAP_SIZE 63*1024*1024 // Grab nearly the whole SDRAM.
#define HEAP_SIZE 1024 * 256 // 256KB
#define MAX_NUM_SIGNALS 32
#define NUM_REVERBS 6

// The knobs scale a reverb's size and decay by up to 10 times
// in either direction, which is 3.32 octaves.
#define KNOB_OCTAVES 3.3219281f

// The size at the bottom of the knob's range, with 5 volts of CV.
#define MIN_SIZE 0.003125f
#define MIN_DECAY 0.1f
#define MAX_DECAY 10.0f

FixedCapStr<20> displayStr;

uint8_t memory[HEAP_SIZE];
struct sig_AllocatorHeap heap = {
    .length = HEAP_SIZE,
    .memory = (void*) memory
};
struct sig_Allocator allocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &heap
};

uint8_t DSY_SDRAM_BSS delayLineMemory[DELAY_LINE_HEAP_SIZE];
struct sig_AllocatorHeap delayLineHeap = {
    .length = DELAY_LINE_HEAP_SIZE,
    .memory = (void*) delayLineMemory
};
struct sig_Allocator delayLineAllocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &delayLineHeap
};

struct sig_Signal* listStorage[MAX_NUM_SIGNALS];
struct sig_List signals;
struct sig_SignalListEvaluator* evaluator;
sig::libdaisy::DaisyHost<kxmx::bluemchen::BluemchenDevice> host;

/**
 * @brief A reverb that can be selected with the encoder.
 */
struct ReverbEntry {
    /**
     * @brief The name to display.
     */
    const char* name;

    /**
     * @brief The name to display for the reverb's decay value.
     */
    const char* decayLabel;

    /**
     * @brief The function that creates the reverb.
     */
    sig_dsp_Reverb_newFn newReverb;
};

const struct ReverbEntry reverbEntries[NUM_REVERBS] = {
    {"Schroed61", "g", sig_dsp_Schroeder1961Reverb_new},
    {"Schroed62", "g", sig_dsp_Schroeder1962Reverb_new},
    {"DodgeJerse", "RVT", sig_dsp_DodgeJerseReverb_new},
    {"Chowning72", "RVT", sig_dsp_Chowning1972Reverb_new},
    {"JCRev", "RVT", sig_dsp_JCRev_new},
    {"Moorer79", "RVT", sig_dsp_Moorer1979Reverb_new}
};
struct sig_dsp_Reverb* reverbs[NUM_REVERBS];

struct sig_host_AudioIn* audioIn;
struct sig_host_EncoderIn* encoder;
struct sig_dsp_ReverbControls* controls;
struct sig_dsp_ScaleOffset* controlDepth;
struct sig_host_FilteredCVIn* sizeKnob;
struct sig_host_FilteredCVIn* sizeCV;
struct sig_dsp_Clamp* size;
struct sig_host_FilteredCVIn* decayKnob;
struct sig_host_FilteredCVIn* decayCV;
struct sig_dsp_Clamp* decay;
struct sig_dsp_ReverbSelector* selector;
struct sig_dsp_ScaleOffset* mixPosition;
struct sig_dsp_Smooth* smoothedMix;
struct sig_dsp_LinearXFade* leftMix;
struct sig_dsp_LinearXFade* rightMix;
struct sig_host_AudioOut* leftOut;
struct sig_host_AudioOut* rightOut;

void DrawLine(int line, bool isLit) {
    host.device.display.SetCursor(0, line * 8);
    host.device.display.WriteString(displayStr.Cstr(), Font_6x8, isLit);
}

void UpdateOled() {
    size_t selection = (size_t) FLOAT_ARRAY(controls->outputs.selection)[0];
    const struct ReverbEntry* entry = &reverbEntries[selection];
    bool isOriginal = FLOAT_ARRAY(controls->outputs.original)[0] > 0.0f;
    float sizeValue = FLOAT_ARRAY(size->outputs.main)[0];
    float decayValue = FLOAT_ARRAY(reverbs[selection]->outputs.decayValue)[0];

    host.device.display.Fill(false);

    // The name is inverted when a reverb has its original settings.
    displayStr.Clear();
    displayStr.Append(entry->name);
    DrawLine(0, !isOriginal);

    displayStr.Clear();
    displayStr.Append("Size ");
    displayStr.AppendFloat(sizeValue, sizeValue < 1.0f ? 3 : 2);
    DrawLine(1, true);

    displayStr.Clear();
    displayStr.Append(entry->decayLabel);
    displayStr.Append(" ");
    displayStr.AppendFloat(decayValue, 2);
    DrawLine(2, true);

    displayStr.Clear();
    displayStr.Append("Mix ");
    displayStr.AppendInt((int) roundf(
        FLOAT_ARRAY(controls->outputs.mix)[0] * 100.0f));
    displayStr.Append("%");
    DrawLine(3, true);

    host.device.display.Update();
}

struct sig_host_FilteredCVIn* addCVIn(struct sig_SignalContext* context,
    struct sig_Status* status, int control, float scale, float offset) {
    struct sig_host_FilteredCVIn* cvIn = sig_host_FilteredCVIn_new(&allocator,
        context, status);
    cvIn->hardware = &host.device.hardware;
    cvIn->parameters.control = control;
    cvIn->parameters.scale = scale;
    cvIn->parameters.offset = offset;
    sig_List_append(&signals, cvIn, status);

    return cvIn;
}

// Sums a knob and a CV in octaves, converting them to a scale.
// The scale is 1 when a reverb has its original settings.
struct sig_dsp_Clamp* addScale(struct sig_SignalContext* context,
    struct sig_Status* status, struct sig_host_FilteredCVIn* knob,
    struct sig_host_FilteredCVIn* cv, float min, float max) {
    struct sig_dsp_BinaryOp* octaves = sig_dsp_Add_new(&allocator, context,
        status);
    octaves->inputs.left = knob->outputs.main;
    octaves->inputs.right = cv->outputs.main;
    sig_List_append(&signals, octaves, status);

    struct sig_dsp_BinaryOp* scaledOctaves = sig_dsp_Mul_new(&allocator,
        context, status);
    scaledOctaves->inputs.left = octaves->outputs.main;
    scaledOctaves->inputs.right = controlDepth->outputs.main;
    sig_List_append(&signals, scaledOctaves, status);

    struct sig_dsp_LinearToFreq* scale = sig_dsp_LinearToFreq_new(&allocator,
        context, status);
    scale->inputs.source = scaledOctaves->outputs.main;
    scale->parameters.middleFreq = 1.0f;
    sig_List_append(&signals, scale, status);

    struct sig_dsp_Clamp* clamp = sig_dsp_Clamp_new(&allocator, context,
        status);
    clamp->inputs.source = scale->outputs.main;
    clamp->parameters.min = min;
    clamp->parameters.max = max;
    sig_List_append(&signals, clamp, status);

    return clamp;
}

struct sig_dsp_LinearXFade* addMix(struct sig_SignalContext* context,
    struct sig_Status* status, float_array_ptr reverbOutput) {
    struct sig_dsp_LinearXFade* mix = sig_dsp_LinearXFade_new(&allocator,
        context, status);
    mix->inputs.left = audioIn->outputs.main;
    mix->inputs.right = reverbOutput;
    mix->inputs.mix = smoothedMix->outputs.main;
    sig_List_append(&signals, mix, status);

    return mix;
}

struct sig_host_AudioOut* addAudioOut(struct sig_SignalContext* context,
    struct sig_Status* status, int channel, float_array_ptr source) {
    struct sig_host_AudioOut* out = sig_host_AudioOut_new(&allocator, context,
        status);
    out->hardware = &host.device.hardware;
    out->parameters.channel = channel;
    out->inputs.source = source;
    sig_List_append(&signals, out, status);

    return out;
}

void buildSignalGraph(struct sig_SignalContext* context,
    struct sig_Status* status) {
    audioIn = sig_host_AudioIn_new(&allocator, context, status);
    audioIn->hardware = &host.device.hardware;
    audioIn->parameters.channel = sig_host_AUDIO_IN_1;
    sig_List_append(&signals, audioIn, status);

    encoder = sig_host_EncoderIn_new(&allocator, context, status);
    encoder->hardware = &host.device.hardware;
    encoder->parameters.turnControl = sig_host_ENCODER_1;
    encoder->parameters.buttonControl = sig_host_BUTTON_1;
    sig_List_append(&signals, encoder, status);

    controls = sig_dsp_ReverbControls_new(&allocator, context, status);
    controls->inputs.increment = encoder->outputs.increment;
    controls->inputs.button = encoder->outputs.button;
    controls->parameters.numReverbs = NUM_REVERBS;
    sig_List_append(&signals, controls, status);

    controlDepth = sig_dsp_ScaleOffset_new(&allocator, context, status);
    controlDepth->inputs.source = controls->outputs.smoothedOriginal;
    controlDepth->parameters.scale = -1.0f;
    controlDepth->parameters.offset = 1.0f;
    sig_List_append(&signals, controlDepth, status);

    sizeKnob = addCVIn(context, status, sig_host_KNOB_1, KNOB_OCTAVES * 2.0f,
        -KNOB_OCTAVES);
    // Lots of smoothing to help with the pitch shift that occurs
    // when modulating a delay line.
    sizeKnob->parameters.time = 0.25f;
    // The resonance of a reverb goes up in pitch as its size goes down,
    // so the CV is inverted to track 1 volt per octave.
    sizeCV = addCVIn(context, status, sig_host_CV_IN_1, -5.0f, 0.0f);
    size = addScale(context, status, sizeKnob, sizeCV, MIN_SIZE,
        sig_dsp_Reverb_MAX_SIZE);

    decayKnob = addCVIn(context, status, sig_host_KNOB_2, KNOB_OCTAVES * 2.0f,
        -KNOB_OCTAVES);
    decayCV = addCVIn(context, status, sig_host_CV_IN_2, KNOB_OCTAVES, 0.0f);
    decay = addScale(context, status, decayKnob, decayCV, MIN_DECAY,
        MAX_DECAY);

    for (size_t i = 0; i < NUM_REVERBS; i++) {
        reverbs[i] = reverbEntries[i].newReverb(&allocator, context, status);
        reverbs[i]->inputs.size = size->outputs.main;
        reverbs[i]->inputs.decay = decay->outputs.main;
        reverbs[i]->inputs.sourceLevel = controls->outputs.smoothedOriginal;
    }

    selector = sig_dsp_ReverbSelector_new(&allocator, context, reverbs,
        NUM_REVERBS, status);
    selector->inputs.source = audioIn->outputs.main;
    selector->inputs.selection = controls->outputs.selection;
    sig_List_append(&signals, selector, status);

    mixPosition = sig_dsp_ScaleOffset_new(&allocator, context, status);
    mixPosition->inputs.source = controls->outputs.mix;
    mixPosition->parameters.scale = 2.0f;
    mixPosition->parameters.offset = -1.0f;
    sig_List_append(&signals, mixPosition, status);

    smoothedMix = sig_dsp_Smooth_new(&allocator, context, status);
    smoothedMix->inputs.source = mixPosition->outputs.main;
    smoothedMix->parameters.time = 0.05f;
    sig_List_append(&signals, smoothedMix, status);

    leftMix = addMix(context, status, selector->outputs.left);
    rightMix = addMix(context, status, selector->outputs.right);
    leftOut = addAudioOut(context, status, sig_host_AUDIO_OUT_1,
        leftMix->outputs.main);
    rightOut = addAudioOut(context, status, sig_host_AUDIO_OUT_2,
        rightMix->outputs.main);
}

int main(void) {
    allocator.impl->init(&allocator);

    struct sig_AudioSettings audioSettings = {
        .sampleRate = SAMPLERATE,
        .numChannels = 2,
        .blockSize = BLOCK_SIZE
    };

    struct sig_Status status;
    sig_Status_init(&status);
    sig_List_init(&signals, (void**) &listStorage, MAX_NUM_SIGNALS);

    evaluator = sig_SignalListEvaluator_new(&allocator, &signals, &status);
    host.Init(&audioSettings, (struct sig_SignalEvaluator*) evaluator);

    // Can't write to memory in SDRAM until after the board has
    // been initialized.
    delayLineAllocator.impl->init(&delayLineAllocator);

    struct sig_SignalContext* context = sig_SignalContext_new(&allocator,
        &audioSettings, &status);
    context->allocator = &delayLineAllocator;
    buildSignalGraph(context, &status);
    sig_prepareSignals(&signals, context, &status);
    sig::libdaisy::HaltOnError(&status);
    host.Start();

    while (1) {
        sig_dsp_ReverbSelector_clearStale(selector, context);
        UpdateOled();
    }
}
