#include <libsignaletic.h>
#include "../../../../include/kxmx-bluemchen-device.hpp"
#include "../../../../shared/include/feedback-gain.h"

FixedCapStr<20> displayStr;

#define SAMPLERATE 96000
#define MAX_DELAY_LINE_LENGTH SAMPLERATE * 1 // 1 second.
#define DELAY_LINE_HEAP_SIZE 63*1024*1024 // Grab nearly the whole SDRAM.
#define HEAP_SIZE 1024 * 256 // 256KB
#define MAX_NUM_SIGNALS 32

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
    .memory = (void *) delayLineMemory
};
struct sig_Allocator delayLineAllocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &delayLineHeap
};

struct sig_dsp_Signal* listStorage[MAX_NUM_SIGNALS];
struct sig_List signals;
struct sig_dsp_SignalListEvaluator* evaluator;

DaisyHost<kxmx::bluemchen::BluemchenDevice> host;

struct sig_host_AudioIn* audioIn;
struct sig_host_FilteredCVIn* delayTimeScaleKnob;
struct sig_host_FilteredCVIn* reverbTimeKnob;
struct sig_dsp_ConstantValue* apGain;

struct sig_DelayLine* ap1DL;
struct sig_dsp_ConstantValue* ap1DelayTime;
struct sig_dsp_BinaryOp* ap1ScaledDelayTime;
struct sig_dsp_Allpass* ap1;
struct sig_DelayLine* ap2DL;
struct sig_dsp_ConstantValue* ap2DelayTime;
struct sig_dsp_BinaryOp* ap2ScaledDelayTime;
struct sig_dsp_Allpass* ap2;
struct sig_DelayLine* ap3DL;
struct sig_dsp_ConstantValue* ap3DelayTime;
struct sig_dsp_BinaryOp* ap3ScaledDelayTime;
struct sig_dsp_Allpass* ap3;

struct sig_dsp_ConstantValue* combLPFCoefficient;
struct sig_DelayLine* c1DL;
struct sig_dsp_ConstantValue* c1DelayTime;
struct sig_dsp_BinaryOp* c1ScaledDelayTime;
struct sig_dsp_FeedbackGain* c1Gain;
struct sig_dsp_Comb* c1;
struct sig_DelayLine* c2DL;
struct sig_dsp_ConstantValue* c2DelayTime;
struct sig_dsp_BinaryOp* c2ScaledDelayTime;
struct sig_dsp_FeedbackGain* c2Gain;
struct sig_dsp_Comb* c2;
struct sig_DelayLine* c3DL;
struct sig_dsp_ConstantValue* c3DelayTime;
struct sig_dsp_BinaryOp* c3ScaledDelayTime;
struct sig_dsp_FeedbackGain* c3Gain;
struct sig_dsp_Comb* c3;
struct sig_DelayLine* c4DL;
struct sig_dsp_ConstantValue* c4DelayTime;
struct sig_dsp_BinaryOp* c4ScaledDelayTime;
struct sig_dsp_FeedbackGain* c4Gain;
struct sig_dsp_Comb* c4;

struct sig_dsp_BinaryOp* c1c3Sum;
struct sig_dsp_BinaryOp* c2c4Sum;
struct sig_dsp_BinaryOp* leftSum;
struct sig_dsp_BinaryOp* rightSum;
struct sig_dsp_ConstantValue* combGain;
struct sig_dsp_BinaryOp* scaledLeft;
struct sig_dsp_BinaryOp* scaledRight;

struct sig_host_AudioOut* leftOut;
struct sig_host_AudioOut* rightOut;

void UpdateOled() {
    host.device.display.Fill(false);

    displayStr.Clear();
    displayStr.Append("1972");
    host.device.display.SetCursor(0, 0);
    host.device.display.WriteString(displayStr.Cstr(), Font_6x8, true);

    displayStr.Clear();
    displayStr.Append("Del ");
    displayStr.AppendFloat(delayTimeScaleKnob->outputs.main[0], 2);
    host.device.display.SetCursor(0, 8);
    host.device.display.WriteString(displayStr.Cstr(), Font_6x8, true);

    displayStr.Clear();
    displayStr.Append("RVT ");
    displayStr.AppendFloat(reverbTimeKnob->outputs.main[0], 2);
    host.device.display.SetCursor(0, 16);
    host.device.display.WriteString(displayStr.Cstr(), Font_6x8, true);
    host.device.display.Update();
}

void buildSignalGraph(struct sig_SignalContext* context,
     struct sig_Status* status) {
    // Parameters are from John Chowning's RV instrument, 1972:
    // https://www.saildart.org/SECT[JC1,MUS]
    // https://ccrma.stanford.edu/~jos/pasp/Schroeder_Reverberators.html
    // The listing has delay times in samples at 25KHz.
    // Node     Delay Time      Samples     G
    // ap1      0.01388 sec     347         0.7
    // ap2      0.00452 sec     113         0.7
    // ap3      0.00148 sec     37          0.7
    // c1       0.06404 sec     1601        0.802
    // c2       0.07468 sec     1867        0.773
    // c3       0.08212 sec     2053        0.753
    // c4       0.09004 sec     2251        0.733
    // (The gains of the combs calculate as a reverberation time of 2 seconds).
    //
    // The listing has four outputs:
    // A = c1 + c2 + c3 + c4, B = -A
    // C = -c1 + c2 - c3 + c4, D = -C
    // The left output is A and the right output is C.

    audioIn = sig_host_AudioIn_new(&allocator, context);
    audioIn->hardware = &host.device.hardware;
    sig_List_append(&signals, audioIn, status);
    audioIn->parameters.channel = sig_host_AUDIO_IN_1;

    delayTimeScaleKnob = sig_host_FilteredCVIn_new(&allocator, context);
    delayTimeScaleKnob->hardware = &host.device.hardware;
    sig_List_append(&signals, delayTimeScaleKnob, status);
    delayTimeScaleKnob->parameters.control = sig_host_KNOB_1;
    delayTimeScaleKnob->parameters.scale = 9.999f;
    delayTimeScaleKnob->parameters.offset = 0.001f;
    // Lots of smoothing to help with the pitch shift that occurs
    // when modulating a delay line.
    delayTimeScaleKnob->parameters.time = 0.25f;

    reverbTimeKnob = sig_host_FilteredCVIn_new(&allocator, context);
    reverbTimeKnob->hardware = &host.device.hardware;
    sig_List_append(&signals, reverbTimeKnob, status);
    reverbTimeKnob->parameters.control = sig_host_KNOB_2;
    reverbTimeKnob->parameters.scale = 9.9f;
    reverbTimeKnob->parameters.offset = 0.1f;

    apGain = sig_dsp_ConstantValue_new(&allocator, context, 0.7f);
    combLPFCoefficient = sig_dsp_ConstantValue_new(&allocator, context, 0.0f);

    /** Series All Pass **/
    ap1DL = sig_DelayLine_new(&delayLineAllocator, MAX_DELAY_LINE_LENGTH);
    ap1DelayTime = sig_dsp_ConstantValue_new(&allocator, context, 0.01388f);
    ap1ScaledDelayTime = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, ap1ScaledDelayTime, status);
    ap1ScaledDelayTime->inputs.left = ap1DelayTime->outputs.main;
    ap1ScaledDelayTime->inputs.right = delayTimeScaleKnob->outputs.main;
    ap1 = sig_dsp_Allpass_new(&allocator, context);
    sig_List_append(&signals, ap1, status);
    ap1->delayLine = ap1DL;
    ap1->inputs.source = audioIn->outputs.main;
    ap1->inputs.delayTime = ap1ScaledDelayTime->outputs.main;
    ap1->inputs.g = apGain->outputs.main;

    ap2DL = sig_DelayLine_new(&delayLineAllocator, MAX_DELAY_LINE_LENGTH);
    ap2DelayTime = sig_dsp_ConstantValue_new(&allocator, context, 0.00452f);
    ap2ScaledDelayTime = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, ap2ScaledDelayTime, status);
    ap2ScaledDelayTime->inputs.left = ap2DelayTime->outputs.main;
    ap2ScaledDelayTime->inputs.right = delayTimeScaleKnob->outputs.main;
    ap2 = sig_dsp_Allpass_new(&allocator, context);
    sig_List_append(&signals, ap2, status);
    ap2->delayLine = ap2DL;
    ap2->inputs.source = ap1->outputs.main;
    ap2->inputs.delayTime = ap2ScaledDelayTime->outputs.main;
    ap2->inputs.g = apGain->outputs.main;

    ap3DL = sig_DelayLine_new(&delayLineAllocator, MAX_DELAY_LINE_LENGTH);
    ap3DelayTime = sig_dsp_ConstantValue_new(&allocator, context, 0.00148f);
    ap3ScaledDelayTime = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, ap3ScaledDelayTime, status);
    ap3ScaledDelayTime->inputs.left = ap3DelayTime->outputs.main;
    ap3ScaledDelayTime->inputs.right = delayTimeScaleKnob->outputs.main;
    ap3 = sig_dsp_Allpass_new(&allocator, context);
    sig_List_append(&signals, ap3, status);
    ap3->delayLine = ap3DL;
    ap3->inputs.source = ap2->outputs.main;
    ap3->inputs.delayTime = ap3ScaledDelayTime->outputs.main;
    ap3->inputs.g = apGain->outputs.main;

    /** Parallel Combs **/
    c1DL = sig_DelayLine_new(&delayLineAllocator, MAX_DELAY_LINE_LENGTH);
    c1DelayTime = sig_dsp_ConstantValue_new(&allocator, context, 0.06404f);
    c1ScaledDelayTime = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, c1ScaledDelayTime, status);
    c1ScaledDelayTime->inputs.left = c1DelayTime->outputs.main;
    c1ScaledDelayTime->inputs.right = delayTimeScaleKnob->outputs.main;
    c1Gain = sig_dsp_FeedbackGain_new(&allocator, context);
    sig_List_append(&signals, c1Gain, status);
    c1Gain->inputs.delayTime = c1ScaledDelayTime->outputs.main;
    c1Gain->inputs.decayTime = reverbTimeKnob->outputs.main;
    c1 = sig_dsp_Comb_new(&allocator, context);
    sig_List_append(&signals, c1, status);
    c1->delayLine = c1DL;
    c1->inputs.source = ap3->outputs.main;
    c1->inputs.feedbackGain = c1Gain->outputs.main;
    c1->inputs.delayTime = c1ScaledDelayTime->outputs.main;
    c1->inputs.lpfCoefficient = combLPFCoefficient->outputs.main;

    c2DL = sig_DelayLine_new(&delayLineAllocator, MAX_DELAY_LINE_LENGTH);
    c2DelayTime = sig_dsp_ConstantValue_new(&allocator, context, 0.07468f);
    c2ScaledDelayTime = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, c2ScaledDelayTime, status);
    c2ScaledDelayTime->inputs.left = c2DelayTime->outputs.main;
    c2ScaledDelayTime->inputs.right = delayTimeScaleKnob->outputs.main;
    c2Gain = sig_dsp_FeedbackGain_new(&allocator, context);
    sig_List_append(&signals, c2Gain, status);
    c2Gain->inputs.delayTime = c2ScaledDelayTime->outputs.main;
    c2Gain->inputs.decayTime = reverbTimeKnob->outputs.main;
    c2 = sig_dsp_Comb_new(&allocator, context);
    sig_List_append(&signals, c2, status);
    c2->delayLine = c2DL;
    c2->inputs.source = ap3->outputs.main;
    c2->inputs.feedbackGain = c2Gain->outputs.main;
    c2->inputs.delayTime = c2ScaledDelayTime->outputs.main;
    c2->inputs.lpfCoefficient = combLPFCoefficient->outputs.main;

    c3DL = sig_DelayLine_new(&delayLineAllocator, MAX_DELAY_LINE_LENGTH);
    c3DelayTime = sig_dsp_ConstantValue_new(&allocator, context, 0.08212f);
    c3ScaledDelayTime = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, c3ScaledDelayTime, status);
    c3ScaledDelayTime->inputs.left = c3DelayTime->outputs.main;
    c3ScaledDelayTime->inputs.right = delayTimeScaleKnob->outputs.main;
    c3Gain = sig_dsp_FeedbackGain_new(&allocator, context);
    sig_List_append(&signals, c3Gain, status);
    c3Gain->inputs.delayTime = c3ScaledDelayTime->outputs.main;
    c3Gain->inputs.decayTime = reverbTimeKnob->outputs.main;
    c3 = sig_dsp_Comb_new(&allocator, context);
    sig_List_append(&signals, c3, status);
    c3->delayLine = c3DL;
    c3->inputs.source = ap3->outputs.main;
    c3->inputs.feedbackGain = c3Gain->outputs.main;
    c3->inputs.delayTime = c3ScaledDelayTime->outputs.main;
    c3->inputs.lpfCoefficient = combLPFCoefficient->outputs.main;

    c4DL = sig_DelayLine_new(&delayLineAllocator, MAX_DELAY_LINE_LENGTH);
    c4DelayTime = sig_dsp_ConstantValue_new(&allocator, context, 0.09004f);
    c4ScaledDelayTime = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, c4ScaledDelayTime, status);
    c4ScaledDelayTime->inputs.left = c4DelayTime->outputs.main;
    c4ScaledDelayTime->inputs.right = delayTimeScaleKnob->outputs.main;
    c4Gain = sig_dsp_FeedbackGain_new(&allocator, context);
    sig_List_append(&signals, c4Gain, status);
    c4Gain->inputs.delayTime = c4ScaledDelayTime->outputs.main;
    c4Gain->inputs.decayTime = reverbTimeKnob->outputs.main;
    c4 = sig_dsp_Comb_new(&allocator, context);
    sig_List_append(&signals, c4, status);
    c4->delayLine = c4DL;
    c4->inputs.source = ap3->outputs.main;
    c4->inputs.feedbackGain = c4Gain->outputs.main;
    c4->inputs.delayTime = c4ScaledDelayTime->outputs.main;
    c4->inputs.lpfCoefficient = combLPFCoefficient->outputs.main;

    /** Mixing Matrix **/
    c1c3Sum = sig_dsp_Add_new(&allocator, context);
    sig_List_append(&signals, c1c3Sum, status);
    c1c3Sum->inputs.left = c1->outputs.main;
    c1c3Sum->inputs.right = c3->outputs.main;

    c2c4Sum = sig_dsp_Add_new(&allocator, context);
    sig_List_append(&signals, c2c4Sum, status);
    c2c4Sum->inputs.left = c2->outputs.main;
    c2c4Sum->inputs.right = c4->outputs.main;

    leftSum = sig_dsp_Add_new(&allocator, context);
    sig_List_append(&signals, leftSum, status);
    leftSum->inputs.left = c2c4Sum->outputs.main;
    leftSum->inputs.right = c1c3Sum->outputs.main;

    rightSum = sig_dsp_Sub_new(&allocator, context);
    sig_List_append(&signals, rightSum, status);
    rightSum->inputs.left = c2c4Sum->outputs.main;
    rightSum->inputs.right = c1c3Sum->outputs.main;

    combGain = sig_dsp_ConstantValue_new(&allocator, context, 0.2f);
    scaledLeft = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, scaledLeft, status);
    scaledLeft->inputs.left = leftSum->outputs.main;
    scaledLeft->inputs.right = combGain->outputs.main;

    scaledRight = sig_dsp_Mul_new(&allocator, context);
    sig_List_append(&signals, scaledRight, status);
    scaledRight->inputs.left = rightSum->outputs.main;
    scaledRight->inputs.right = combGain->outputs.main;

    leftOut = sig_host_AudioOut_new(&allocator, context);
    leftOut->hardware = &host.device.hardware;
    sig_List_append(&signals, leftOut, status);
    leftOut->parameters.channel = sig_host_AUDIO_OUT_1;
    leftOut->inputs.source = scaledLeft->outputs.main;

    rightOut = sig_host_AudioOut_new(&allocator, context);
    rightOut->hardware = &host.device.hardware;
    sig_List_append(&signals, rightOut, status);
    rightOut->parameters.channel = sig_host_AUDIO_OUT_2;
    rightOut->inputs.source = scaledRight->outputs.main;
}

int main(void) {
    allocator.impl->init(&allocator);

    struct sig_AudioSettings audioSettings = {
        .sampleRate = SAMPLERATE,
        .numChannels = 2,
        .blockSize = 96
    };

    struct sig_Status status;
    sig_Status_init(&status);
    sig_List_init(&signals, (void**) &listStorage, MAX_NUM_SIGNALS);

    evaluator = sig_dsp_SignalListEvaluator_new(&allocator, &signals);
    host.Init(&audioSettings, (struct sig_dsp_SignalEvaluator*) evaluator);

    // Can't write to memory in SDRAM until after the board has
    // been initialized.
    delayLineAllocator.impl->init(&delayLineAllocator);

    struct sig_SignalContext* context = sig_SignalContext_new(&allocator,
        &audioSettings);
    buildSignalGraph(context, &status);
    host.Start();

    while (1) {
        UpdateOled();
    }
}
