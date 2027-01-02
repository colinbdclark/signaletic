#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unity.h>
#include <tlsf.h>
#include <libsignaletic.h>
#include <buffer-test-utils.h>
#include <oversampling-test-utils.h>

#define FLOAT_EPSILON powf(2, -23)
#define HEAP_SIZE 26214400 // 25 MB
#define BLOCK_SIZE 64

uint8_t heapMemory[HEAP_SIZE];

struct sig_AllocatorHeap heap = {
    .length = HEAP_SIZE,
    .memory = (void*) heapMemory
};

struct sig_Allocator allocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &heap
};

struct sig_AudioSettings mono441kAudioSettings = {
    .blockSize = BLOCK_SIZE,
    .numChannels = 1,
    .sampleRate = 44100.0
};

struct sig_AudioSettings* audioSettings;
struct sig_SignalContext* context;

void setUp(void) {
    allocator.impl->init(&allocator);
    audioSettings = sig_AudioSettings_new(&allocator, NULL);
    context = sig_SignalContext_new(&allocator, audioSettings, NULL);
}

void tearDown(void) {
    sig_AudioSettings_destroy(&allocator, audioSettings);
    sig_SignalContext_destroy(&allocator, context);
}

void test_sig_flooredfmodf(void) {
    TEST_ASSERT_EQUAL_FLOAT(0.7f, sig_flooredfmodf(-0.3f, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sig_flooredfmodf(-1.5f, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_flooredfmodf(-2.0f, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.3f, sig_flooredfmodf(0.3f, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.8f, sig_flooredfmodf(1.8f, 1.0f));
}

void test_sig_fastMod1f(void) {
    TEST_ASSERT_EQUAL_FLOAT(0.7f, sig_fastMod1f(-0.3f));
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sig_fastMod1f(-1.5f));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_fastMod1f(-2.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.3f, sig_fastMod1f(0.3f));
    TEST_ASSERT_EQUAL_FLOAT(0.8f, sig_fastMod1f(1.8f));
}

void test_sig_fastMod1f_staysBelowOne(void) {
    // Adding 1.0 to a tiny negative value would round up to 1.0.
    float wrapped = sig_fastMod1f(-1.0e-9f);
    TEST_ASSERT_TRUE(wrapped < 1.0f);
    TEST_ASSERT_TRUE(wrapped >= 0.0f);
}

void test_sig_clamp(void) {
    // Value within range.
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sig_clamp(0.5f, -1.0f, 1.0f));

    // Too small.
    TEST_ASSERT_EQUAL_FLOAT(-1.0f, sig_clamp(-2.0f, -1.0f, 1.0f));

    // Too big.
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sig_clamp(2.0f, -1.0f, 1.0f));

    // Equal to min.
    TEST_ASSERT_EQUAL_FLOAT(-1.0f, sig_clamp(-1.0f, -1.0f, 1.0f));

    // Equal to max.
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sig_clamp(1.0f, -1.0f, 1.0f));

    // Negative range
    TEST_ASSERT_EQUAL_FLOAT(-0.5f, sig_clamp(-0.5f, -1.0f, 0.0f));

    // Negative value in a positive-only range
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_clamp(-0.5f, 0.0f, 1.0f));

    // Min equals max.
    TEST_ASSERT_EQUAL_FLOAT(3.0f, sig_clamp(100.0f, 3.0f, 3.0f));
}

void test_sig_linearMap_zeroSourceRange(void) {
    // If the source range's length is zero, linearMap should return toMin.
    TEST_ASSERT_EQUAL_FLOAT(7.0f,
        sig_linearMap(100.0f, 3.0f, 3.0f, 7.0f, 42.0f));
    TEST_ASSERT_EQUAL_FLOAT(7.0f,
        sig_linearMap(3.0f, 3.0f, 3.0f, 7.0f, 42.0f));
    TEST_ASSERT_EQUAL_FLOAT(7.0f,
        sig_linearMap(-1000.0f, 3.0f, 3.0f, 7.0f, 42.0f));
}

void test_sig_linearMap_zeroTargetRange(void) {
    // Mapping to a zero-length target range should return toMin.
    TEST_ASSERT_EQUAL_FLOAT(5.0f,
        sig_linearMap(0.0f, 0.0f, 1.0f, 5.0f, 5.0f));
    TEST_ASSERT_EQUAL_FLOAT(5.0f,
        sig_linearMap(0.5f, 0.0f, 1.0f, 5.0f, 5.0f));
    TEST_ASSERT_EQUAL_FLOAT(5.0f,
        sig_linearMap(1.0f, 0.0f, 1.0f, 5.0f, 5.0f));
}

void test_sig_linearMap_identity(void) {
    // [0, 1] -> [0, 1] is an identity transform.
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_linearMap(0.0f, 0.0f, 1.0f, 0.0f, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.5f,
        sig_linearMap(0.5f, 0.0f, 1.0f, 0.0f, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sig_linearMap(1.0f, 0.0f, 1.0f, 0.0f, 1.0f));
}

void test_sig_linearMap_scaling(void) {
    // Map [0, 1] -> [0, 100].
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_linearMap(0.0f, 0.0f, 1.0f, 0.0f, 100.0f));
    TEST_ASSERT_EQUAL_FLOAT(50.0f,
        sig_linearMap(0.5f, 0.0f, 1.0f, 0.0f, 100.0f));
    TEST_ASSERT_EQUAL_FLOAT(100.0f,
        sig_linearMap(1.0f, 0.0f, 1.0f, 0.0f, 100.0f));
}

void test_sig_linearMap_offset(void) {
    // Map [0, 1] -> [10, 20].
    TEST_ASSERT_EQUAL_FLOAT(10.0f,
        sig_linearMap(0.0f, 0.0f, 1.0f, 10.0f, 20.0f));
    TEST_ASSERT_EQUAL_FLOAT(15.0f,
        sig_linearMap(0.5f, 0.0f, 1.0f, 10.0f, 20.0f));
    TEST_ASSERT_EQUAL_FLOAT(20.0f,
        sig_linearMap(1.0f, 0.0f, 1.0f, 10.0f, 20.0f));
}

void test_sig_linearMap_inverted(void) {
    // Map [0, 1] -> [1, 0] (descending target range).
    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sig_linearMap(0.0f, 0.0f, 1.0f, 1.0f, 0.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.5f,
        sig_linearMap(0.5f, 0.0f, 1.0f, 1.0f, 0.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_linearMap(1.0f, 0.0f, 1.0f, 1.0f, 0.0f));
}

void test_sig_linearMap_negativeRange(void) {
    // Map [-1, 1] -> [0, 10].
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_linearMap(-1.0f, -1.0f, 1.0f, 0.0f, 10.0f));
    TEST_ASSERT_EQUAL_FLOAT(5.0f,
        sig_linearMap(0.0f, -1.0f, 1.0f, 0.0f, 10.0f));
    TEST_ASSERT_EQUAL_FLOAT(10.0f,
        sig_linearMap(1.0f, -1.0f, 1.0f, 0.0f, 10.0f));
}

void test_sig_linearMap_bothNegative(void) {
    // Map [-5, -1] -> [-10, -4].
    TEST_ASSERT_EQUAL_FLOAT(-10.0f,
        sig_linearMap(-5.0f, -5.0f, -1.0f, -10.0f, -4.0f));
    TEST_ASSERT_EQUAL_FLOAT(-7.0f,
        sig_linearMap(-3.0f, -5.0f, -1.0f, -10.0f, -4.0f));
    TEST_ASSERT_EQUAL_FLOAT(-4.0f,
        sig_linearMap(-1.0f, -5.0f, -1.0f, -10.0f, -4.0f));
}

void test_sig_linearMap_clampedBelow(void) {
    // Value below fromMin should clamp to toMin.
    TEST_ASSERT_EQUAL_FLOAT(10.0f,
        sig_linearMap(-10.0f, 0.0f, 1.0f, 10.0f, 20.0f));
    TEST_ASSERT_EQUAL_FLOAT(10.0f,
        sig_linearMap(-1.0f, 0.0f, 1.0f, 10.0f, 20.0f));
}

void test_sig_linearMap_clampedAbove(void) {
    // Value above fromMax should clamp to toMax.
    TEST_ASSERT_EQUAL_FLOAT(20.0f,
        sig_linearMap(2.0f, 0.0f, 1.0f, 10.0f, 20.0f));
    TEST_ASSERT_EQUAL_FLOAT(20.0f,
        sig_linearMap(100.0f, 0.0f, 1.0f, 10.0f, 20.0f));
}

void test_sig_linearMap_reversedSourceRange(void) {
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_linearMap(1.0f, 1.0f, 0.0f, 0.0f, 5.0f));
    TEST_ASSERT_EQUAL_FLOAT(1.25f,
        sig_linearMap(0.75f, 1.0f, 0.0f, 0.0f, 5.0f));
    TEST_ASSERT_EQUAL_FLOAT(3.75f,
        sig_linearMap(0.25f, 1.0f, 0.0f, 0.0f, 5.0f));
    TEST_ASSERT_EQUAL_FLOAT(5.0f,
        sig_linearMap(0.0f, 1.0f, 0.0f, 0.0f, 5.0f));

    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_linearMap(2.0f, 1.0f, 0.0f, 0.0f, 5.0f));
    TEST_ASSERT_EQUAL_FLOAT(5.0f,
        sig_linearMap(-1.0f, 1.0f, 0.0f, 0.0f, 5.0f));
}

void test_sig_unipolarToUint12(void) {
    TEST_ASSERT_EQUAL_UINT16(2047, sig_unipolarToUint12(0.5f));
    TEST_ASSERT_EQUAL_UINT16(0, sig_unipolarToUint12(0.0f));
    TEST_ASSERT_EQUAL_UINT16(4095, sig_unipolarToUint12(1.0f));
}

void test_sig_bipolarToUint12(void) {
    TEST_ASSERT_EQUAL_UINT16(4095, sig_bipolarToUint12(1.0f));
    TEST_ASSERT_EQUAL_UINT16(3071, sig_bipolarToUint12(0.5f));
    TEST_ASSERT_EQUAL_UINT16(2047, sig_bipolarToUint12(0.0f));
    TEST_ASSERT_EQUAL_UINT16(1023, sig_bipolarToUint12(-0.5f));
    TEST_ASSERT_EQUAL_UINT16(0, sig_bipolarToUint12(-1.0f));
}

void test_sig_bipolarToInvUint12(void) {
    TEST_ASSERT_EQUAL_UINT16(0, sig_bipolarToInvUint12(1.0f));
    TEST_ASSERT_EQUAL_UINT16(1023, sig_bipolarToInvUint12(0.5f));
    TEST_ASSERT_EQUAL_UINT16(2047, sig_bipolarToInvUint12(0.0f));
    TEST_ASSERT_EQUAL_UINT16(3071, sig_bipolarToInvUint12(-0.5f));
    TEST_ASSERT_EQUAL_UINT16(4095, sig_bipolarToInvUint12(-1.0f));
}

void test_sig_randf(void) {
    size_t numSamples = 8192;

    // Values should be within 0.0 to 1.0
    struct sig_Buffer* firstRun = sig_Buffer_new(&allocator,
        numSamples, NULL);
    sig_Buffer_fill(firstRun, sig_randomFill);
    testAssertBufferValuesInRange(firstRun->samples, numSamples,
        0.0f, 1.0f);

    // Consecutive runs should contain different values.
    struct sig_Buffer* secondRun = sig_Buffer_new(&allocator,
        numSamples, NULL);
    sig_Buffer_fill(secondRun, sig_randomFill);
    testAssertBuffersNotEqual(firstRun->samples, secondRun->samples,
        numSamples);

    // Using the same seed for each run
    // should produce identical results.
    struct sig_Buffer* thirdRun = sig_Buffer_new(&allocator,
        numSamples, NULL);
    struct sig_Buffer* fourthRun = sig_Buffer_new(&allocator,
        numSamples, NULL);
    sig_randf_seed(1);
    sig_Buffer_fill(thirdRun, sig_randomFill);

    sig_randf_seed(1);
    sig_Buffer_fill(fourthRun, sig_randomFill);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(thirdRun->samples,
        fourthRun->samples, numSamples);
}

void test_sig_randf_seed(void) {
    // The precomputed static state behind sig_randf must match a fresh
    // seed of 1, so the Option B initializer can never drift out of
    // sync with sig_Random_seed.
    struct sig_Random expected;
    sig_Random_seed(&expected, 1);

    sig_randf_seed(1);
    for (size_t i = 0; i < 16; i++) {
        // Store values in local variables because
        // Unity's TEST_ASSERT_EQUAL_FLOAT evaluates its
        // expected argument twice.
        float expectedValue = sig_Random_generate(&expected);
        float actualValue = sig_randf();
        TEST_ASSERT_EQUAL_FLOAT(expectedValue, actualValue);
    }
}

void test_sig_Random_withinRange(void) {
    size_t numSamples = 8192;
    struct sig_Random rng;
    sig_Random_init(&rng, 42);

    // All values should be between 0.0 and 1.0, inclusive.
    int32_t failureIdx = -1;
    for (int32_t i = 0; i < numSamples; i++) {
        float value = sig_Random_generate(&rng);
        if (value < 0.0f || value > 1.0f) {
            failureIdx = i;
            break;
        }
    }

    TEST_ASSERT_EQUAL_INT32_MESSAGE(-1, failureIdx,
        "Value at index was not within [0.0, 1.0].");
}

void test_sig_Random_mean(void) {
    size_t numSamples = 32768;
    struct sig_Random rng;
    sig_Random_init(&rng, 42);

    // The mean of a uniform generator between 0.0 and 1.0 should
    // be approximately 0.5.
    double sum = 0.0;
    for (size_t i = 0; i < numSamples; i++) {
        sum += (double) sig_Random_generate(&rng);
    }
    float mean = (float) (sum / (double) numSamples);

    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.01f, 0.5f, mean,
        "The mean of many random values should be approximately 0.5");
}

void test_sig_Random_reproducibility(void) {
    size_t numSamples = 1024;

    // Two generators seeded identically should produce
    // the exact same sequences.
    struct sig_Random* first = sig_Random_new(&allocator, 99, NULL);
    struct sig_Random* second = sig_Random_new(&allocator, 99, NULL);
    for (size_t i = 0; i < numSamples; i++) {
        uint32_t firstValue = sig_Random_nextU32(first);
        uint32_t secondValue = sig_Random_nextU32(second);
        TEST_ASSERT_EQUAL_HEX32(firstValue, secondValue);
    }
    sig_Random_destroy(&allocator, first);
    sig_Random_destroy(&allocator, second);

    // Re-seeding a generator mid-stream restarts
    // the sequence, confirming that the same seed
    // will reproduce the sequence.
    struct sig_Random* roving = sig_Random_new(&allocator, 7, NULL);
    uint32_t reference[16];
    for (size_t i = 0; i < 16; i++) {
        reference[i] = sig_Random_nextU32(roving);
    }
    for (size_t i = 0; i < 100; i++) {
        sig_Random_nextU32(roving);
    }
    sig_Random_seed(roving, 7);
    for (size_t i = 0; i < 16; i++) {
        uint32_t value = sig_Random_nextU32(roving);
        TEST_ASSERT_EQUAL_HEX32(reference[i], value);
    }
    sig_Random_destroy(&allocator, roving);
}

void test_sig_Random_independence(void) {
    size_t numSamples = 256;
    uint32_t referenceA[256];
    uint32_t referenceB[256];

    // Capture each generator's sequence in isolation.
    struct sig_Random* soloA = sig_Random_new(&allocator, 11, NULL);
    for (size_t i = 0; i < numSamples; i++) {
        referenceA[i] = sig_Random_nextU32(soloA);
    }
    sig_Random_destroy(&allocator, soloA);

    struct sig_Random* soloB = sig_Random_new(&allocator, 22, NULL);
    for (size_t i = 0; i < numSamples; i++) {
        referenceB[i] = sig_Random_nextU32(soloB);
    }
    sig_Random_destroy(&allocator, soloB);

    // sig_Random instances should to be isolated from each other.
    // Confirm this by generating interleaving numbers,
    // and the sequence should be as expected.
    struct sig_Random* a = sig_Random_new(&allocator, 11, NULL);
    struct sig_Random* b = sig_Random_new(&allocator, 22, NULL);
    for (size_t i = 0; i < numSamples; i++) {
        uint32_t aValue = sig_Random_nextU32(a);
        uint32_t bValue = sig_Random_nextU32(b);
        TEST_ASSERT_EQUAL_HEX32(referenceA[i], aValue);
        TEST_ASSERT_EQUAL_HEX32(referenceB[i], bValue);
    }
    sig_Random_destroy(&allocator, a);
    sig_Random_destroy(&allocator, b);
}

int listItems[4];

void test_sig_List_insert_atStart(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_List* list = sig_List_new(&allocator, 4, NULL);
    sig_List_append(list, &listItems[1], &status);
    sig_List_append(list, &listItems[2], &status);

    sig_List_insert(list, 0, &listItems[0], &status);

    void* expected[3] = {&listItems[0], &listItems[1], &listItems[2]};
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_size_t(3, list->length);
    TEST_ASSERT_EQUAL_PTR_ARRAY(expected, list->items, 3);
    sig_List_destroy(&allocator, list);
}

void test_sig_List_insert_inMiddle(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_List* list = sig_List_new(&allocator, 4, NULL);
    sig_List_append(list, &listItems[0], &status);
    sig_List_append(list, &listItems[2], &status);

    sig_List_insert(list, 1, &listItems[1], &status);

    void* expected[3] = {&listItems[0], &listItems[1], &listItems[2]};
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_size_t(3, list->length);
    TEST_ASSERT_EQUAL_PTR_ARRAY(expected, list->items, 3);
    sig_List_destroy(&allocator, list);
}

void test_sig_List_remove_first(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_List* list = sig_List_new(&allocator, 4, NULL);
    sig_List_append(list, &listItems[0], &status);
    sig_List_append(list, &listItems[1], &status);
    sig_List_append(list, &listItems[2], &status);

    void* removed = sig_List_remove(list, 0, &status);

    void* expected[2] = {&listItems[1], &listItems[2]};
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_PTR(&listItems[0], removed);
    TEST_ASSERT_EQUAL_size_t(2, list->length);
    TEST_ASSERT_EQUAL_PTR_ARRAY(expected, list->items, 2);
    sig_List_destroy(&allocator, list);
}

void test_sig_List_remove_fromMiddle(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_List* list = sig_List_new(&allocator, 4, NULL);
    for (size_t i = 0; i < 4; i++) {
        sig_List_append(list, &listItems[i], &status);
    }

    void* removed = sig_List_remove(list, 1, &status);

    void* expected[3] = {&listItems[0], &listItems[2], &listItems[3]};
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_PTR(&listItems[1], removed);
    TEST_ASSERT_EQUAL_size_t(3, list->length);
    TEST_ASSERT_EQUAL_PTR_ARRAY(expected, list->items, 3);
    sig_List_destroy(&allocator, list);
}

void test_sig_midiToFreq(void) {
    // 69 A 440
    float actual = sig_midiToFreq(69.0f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(FLOAT_EPSILON, 440.0f, actual,
        "MIDI A4 should be 440 Hz");

    // 60 Middle C 261.63
    actual = sig_midiToFreq(60.0f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, sig_FREQ_C4, actual,
        "MIDI C3 should be 261.63 Hz");

    // MIDI 0
    actual = sig_midiToFreq(0.0f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, 8.176f, actual,
        "MIDI 0 should be 8.18 Hz");

    // Quarter tone
    actual = sig_midiToFreq(60.5f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, 269.29f, actual,
        "A quarter tone above C3 should be 269.29 Hz");

    // Negative MIDI note numbers should return viable frequencies.
    actual = sig_midiToFreq(-60.0f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, 0.2555, actual,
        "A negative MIDI number should return a negative frequency.");
}

void test_sig_freqToMidi(void) {
    // 69 A 440
    float actual = sig_freqToMidi(440.0f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(FLOAT_EPSILON, 69.0f, actual,
        "MIDI A4 should be 440 Hz");

    // 60 Middle C 261.63
    actual = sig_freqToMidi(sig_FREQ_C4);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005f, 60.0f, actual,
        "MIDI C3 should be 261.63 Hz");

    // MIDI 0
    actual = sig_freqToMidi(8.176f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005f, 0.0f, actual,
        "MIDI 0 should be 8.18 Hz");

    // Quarter tone
    actual = sig_freqToMidi(269.29f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005f, 60.5f, actual,
        "A quarter tone above C3 should be 269.29 Hz");

    // Negative MIDI note numbers should return viable frequencies.
    actual = sig_freqToMidi(0.2555f);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005f, -60.0f, actual,
        "A negative MIDI number should return a negative frequency.");
}

void test_sig_sig_linearToFreq(void) {
    // 0.0f - 0V - Middle C4 - 261.626
    float actual = sig_linearToFreq(0.0f, sig_FREQ_C4);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(sig_FREQ_C4, actual,
        "0.0f should be middle C 261.626 Hz");

    // 0.75f - 0.75V - A4 440
    actual = sig_linearToFreq(0.75f, sig_FREQ_C4);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, 440.0f, actual,
        "3/4 of a volt should be 440 Hz");

    // 2.5V - F#6 - 1479.98
    actual = sig_linearToFreq(2.5f, sig_FREQ_C4);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, 1479.98f, actual,
        "2.5V should be F#5 739.99 Hz");

    // -1.25 - A2 - 110 Hz
    actual = sig_linearToFreq(-1.25f, sig_FREQ_C4);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, 110.0f, actual,
        "-1.25V should be A2 110 Hz");

}

void test_sig_sig_freqToLinear(void) {
    // 0.0f - 0V - Middle C4 - 261.626 - 20Vpp
    float actual = sig_freqToLinear(sig_FREQ_C4, sig_FREQ_C4);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(0.0f, actual,
        "0.0f should be middle C 261.626 Hz");

    // 0.75f - 0.75V - A4 440 - 1Vpp
    actual = sig_freqToLinear(440.0f, sig_FREQ_C4);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.001f, 0.75f, actual,
        "3/4 of a volt should be 440 Hz");

    // 2.5V - F#6 - 1479.98 - 10Vpp
    actual = sig_freqToLinear(1479.98f, sig_FREQ_C4);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, 2.5f, actual,
        "2.5V should be F#5 739.99 Hz");

    // -1.25 - A2 - 110 Hz
    actual = sig_freqToLinear(110.0f, sig_FREQ_C4);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.005, -1.25f, actual,
        "-1.25V should be A2 110 Hz");
}

void test_sig_fillWithValue(void) {
    float actual[BLOCK_SIZE];
    float expected[BLOCK_SIZE];
    for (size_t i = 0; i < BLOCK_SIZE; i++) {
        expected[i] = 440.4f;
    };

    sig_fillWithValue(actual, BLOCK_SIZE, 440.4f);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, actual, BLOCK_SIZE);
}

void test_sig_fillWithSilence(void) {
    float buffer[16];
    sig_fillWithSilence(buffer, 16);
    testAssertBufferIsSilent(&allocator, buffer, 16);
}

void test_sig_AudioSettings_new(void) {
    struct sig_AudioSettings* s = sig_AudioSettings_new(&allocator, NULL);

    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(sig_DEFAULT_AUDIOSETTINGS.sampleRate,
        s->sampleRate, "The sample rate should be set to the default.");

    TEST_ASSERT_EQUAL_size_t_MESSAGE(sig_DEFAULT_AUDIOSETTINGS.numChannels,
        s->numChannels, "The channels should be set to the default.");

    TEST_ASSERT_EQUAL_size_t_MESSAGE(sig_DEFAULT_AUDIOSETTINGS.blockSize,
        s->blockSize, "The block size should be set to the default.");

    sig_AudioSettings_destroy(&allocator, s);
}

void test_sig_MALLOC_acceptsAddressOfAllocator(void) {
    struct sig_osc_Oscillator* oscillator = sig_MALLOC(&allocator,
        struct sig_osc_Oscillator);
    TEST_ASSERT_NOT_NULL(oscillator);
    allocator.impl->free(&allocator, oscillator);
}

void test_sig_samplesToSeconds(void) {
    struct sig_AudioSettings* s = sig_AudioSettings_new(&allocator, NULL);

    size_t expected = 48000;
    size_t actual = sig_secondsToSamples(s, 1.0f);
    TEST_ASSERT_EQUAL_size_t_MESSAGE(expected, actual,
        "One second should be the same as the sample rate.");

    expected = 16000;
    actual = sig_secondsToSamples(s, 1.0f/3.0f);
    TEST_ASSERT_EQUAL_size_t_MESSAGE(expected, actual,
        "Even division of sample rate should as expected.");

    // Fractional samples should be rounded: 1/7" = 6857.142857142857143 samps
    expected = 6857;
    actual = sig_secondsToSamples(s, 1.0f/7.0f);
    TEST_ASSERT_EQUAL_size_t_MESSAGE(expected, actual,
        "Fractional samples < 0.5 should be rounded down.");

    // 1/11" = 4363.636363636363757 samps
    expected = 4364;
    actual = sig_secondsToSamples(s, 1.0f/11.0f);
    TEST_ASSERT_EQUAL_size_t_MESSAGE(expected, actual,
        "Fractional samples >= 0.5 should be rounded up.");
}

void test_sig_Audio_Block_newWithValue_testForValue(
    struct sig_Allocator* localAlloc,
    struct sig_AudioSettings* customSettings,
    float value) {
    float* actual = sig_AudioBlock_newWithValue(localAlloc,
        customSettings, value, NULL);
    testAssertBufferContainsValueOnly(&allocator, value, actual,
        customSettings->blockSize);
    sig_AudioBlock_destroy(localAlloc, actual);
}

void test_sig_AudioBlock_newWithValue(void) {
    // Note: This "heap" is actually stored here on the stack,
    // so it needs to stay small, or else has to be moved
    // onto the program's heap. It's here now so that this test
    // is more self-contained.
    char customMemory[32768];
    struct sig_AllocatorHeap customHeap = {
        .length = 32768,
        .memory = customMemory
    };
    struct sig_Allocator localAlloc = {
        .impl = &sig_TLSFAllocatorImpl,
        .heap = &customHeap
    };

    localAlloc.impl->init(&localAlloc);

    struct sig_AudioSettings* customSettings =
        sig_AudioSettings_new(&localAlloc, NULL);

    test_sig_Audio_Block_newWithValue_testForValue(&localAlloc,
        customSettings, 440.0);
    test_sig_Audio_Block_newWithValue_testForValue(&localAlloc,
        customSettings, 0.0);
    test_sig_Audio_Block_newWithValue_testForValue(&localAlloc,
        customSettings, 1.0);
    test_sig_Audio_Block_newWithValue_testForValue(&localAlloc,
        customSettings, 0.0);

    sig_AudioSettings_destroy(&localAlloc, customSettings);
}

void test_sig_interpolate_linear_wrapsAtEnd(void) {
    // The table is the first four samples. The rest of the array
    // contains recognizable values that would be returned if the
    // implementation reads past the end.
    float samples[8] = {
        0.0f, 1.0f, 2.0f, 3.0f, 100.0f, 100.0f, 100.0f, 100.0f
    };
    size_t length = 4;

    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 3.0f,
        sig_interpolate_linear(3.0f, samples, length));

    // Between the last sample and the first.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.5f,
        sig_interpolate_linear(3.5f, samples, length));

    // Exactly at the end of the table, which is the start of the next cycle.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_interpolate_linear(4.0f, samples, length));
}

void test_sig_osc_Oscillator_normalizedPhase(void) {
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_osc_Oscillator_normalizedPhase(0));
    TEST_ASSERT_EQUAL_FLOAT(0.25f,
        sig_osc_Oscillator_normalizedPhase(0x40000000));
    TEST_ASSERT_EQUAL_FLOAT(0.5f,
        sig_osc_Oscillator_normalizedPhase(0x80000000));
    TEST_ASSERT_EQUAL_FLOAT(0.75f,
        sig_osc_Oscillator_normalizedPhase(0xC0000000));

    // Converting all 32 bits of the largest value to a float would round up to
    // 1.0.
    float last = sig_osc_Oscillator_normalizedPhase(0xFFFFFFFF);
    TEST_ASSERT_TRUE(last < 1.0f);
    TEST_ASSERT_TRUE(last > 0.9999999f);
}

void test_sig_osc_Oscillator_phaseIncrement(void) {
    TEST_ASSERT_EQUAL_UINT32(0, sig_osc_Oscillator_phaseIncrement(0.0f));
    TEST_ASSERT_EQUAL_UINT32(0x40000000,
        sig_osc_Oscillator_phaseIncrement(0.25f));
    TEST_ASSERT_EQUAL_UINT32(0x00010000,
        sig_osc_Oscillator_phaseIncrement(1.0f / 65536.0f));

    // Backward movements work by overflowing the accumulator.
    TEST_ASSERT_EQUAL_UINT32(0xC0000000,
        sig_osc_Oscillator_phaseIncrement(-0.25f));
    TEST_ASSERT_EQUAL_UINT32(0xFFFF0000,
        sig_osc_Oscillator_phaseIncrement(-1.0f / 65536.0f));

    // Whole cycles are ignored.
    TEST_ASSERT_EQUAL_UINT32(0, sig_osc_Oscillator_phaseIncrement(3.0f));
    TEST_ASSERT_EQUAL_UINT32(0x40000000,
        sig_osc_Oscillator_phaseIncrement(1.25f));
    TEST_ASSERT_EQUAL_UINT32(0xC0000000,
        sig_osc_Oscillator_phaseIncrement(-2.25f));
    TEST_ASSERT_EQUAL_UINT32(0x40000000,
        sig_osc_Oscillator_phaseIncrement(1000000.25f));

    // Half a cycle forward and half a cycle backward are the same.
    TEST_ASSERT_EQUAL_UINT32(0x80000000,
        sig_osc_Oscillator_phaseIncrement(0.5f));
    TEST_ASSERT_EQUAL_UINT32(0x80000000,
        sig_osc_Oscillator_phaseIncrement(-0.5f));
    TEST_ASSERT_EQUAL_UINT32(0x80000000,
        sig_osc_Oscillator_phaseIncrement(2.5f));

    // Invalid values don't move the phase.
    TEST_ASSERT_EQUAL_UINT32(0, sig_osc_Oscillator_phaseIncrement(NAN));
    TEST_ASSERT_EQUAL_UINT32(0, sig_osc_Oscillator_phaseIncrement(INFINITY));
    TEST_ASSERT_EQUAL_UINT32(0,
        sig_osc_Oscillator_phaseIncrement(-INFINITY));
}

void test_sig_osc_Wavetable_negativePhaseStaysWithinTable(void) {
    // The table is the first four samples. The rest of the array
    // contains recognizable values that would be returned if the
    // implementation reads past the end.
    float samples[8] = {
        5.0f, 5.0f, 5.0f, 5.0f, 100.0f, 100.0f, 100.0f, 100.0f
    };
    struct sig_Buffer table = {
        .length = 4,
        .samples = samples
    };
    struct sig_osc_Wavetable osc;
    sig_osc_Wavetable_init(&osc, &table);
    float eoc = 0.0f;

    // Phase modulation can produce a phase slightly below zero.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.0f,
        sig_osc_Wavetable_generate(&osc, 0.0f, -1.0e-9f, 44100.0f, &eoc));
}

void test_sig_FFT_forward(void) {
    size_t length = 64;
    struct sig_FFT* fft = sig_FFT_new(&allocator, length, NULL);
    float_array_ptr real = sig_samples_new(&allocator, length, NULL);
    float_array_ptr imaginary = sig_samples_new(&allocator, length, NULL);
    for (size_t n = 0; n < length; n++) {
        float t = sig_TWOPI * (float) n / (float) length;
        FLOAT_ARRAY(real)[n] = 0.1f + 0.5f * cosf(3.0f * t) +
            0.25f * sinf(5.0f * t);
        FLOAT_ARRAY(imaginary)[n] = 0.0f;
    }

    sig_FFT_forward(fft, real, imaginary);

    // Component appears in their own bins, scaled by length. Cosine
    // and sine are split between positive and negative frequencies.
    float half = (float) length / 2.0f;
    for (size_t k = 0; k < length; k++) {
        float expectedReal = 0.0f;
        float expectedImaginary = 0.0f;
        if (k == 0) {
            expectedReal = 0.1f * (float) length;
        } else if (k == 3 || k == length - 3) {
            expectedReal = 0.5f * half;
        } else if (k == 5) {
            expectedImaginary = -0.25f * half;
        } else if (k == length - 5) {
            expectedImaginary = 0.25f * half;
        }
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, expectedReal,
            FLOAT_ARRAY(real)[k]);
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, expectedImaginary,
            FLOAT_ARRAY(imaginary)[k]);
    }

    sig_FFT_destroy(&allocator, fft);
}

void test_sig_FFT_forward_shortLengths(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    // The transform of one sample is the sample itself.
    struct sig_FFT* one = sig_FFT_new(&allocator, 1, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    float oneReal[1] = {3.0f};
    float oneImaginary[1] = {-2.0f};
    sig_FFT_forward(one, oneReal, oneImaginary);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, oneReal[0]);
    TEST_ASSERT_EQUAL_FLOAT(-2.0f, oneImaginary[0]);
    sig_FFT_destroy(&allocator, one);

    // The transform of two samples is their sum and their difference.
    sig_Status_reset(&status);
    struct sig_FFT* two = sig_FFT_new(&allocator, 2, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    float twoReal[2] = {3.0f, 1.0f};
    float twoImaginary[2] = {0.5f, -0.25f};
    sig_FFT_forward(two, twoReal, twoImaginary);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 4.0f, twoReal[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.25f, twoImaginary[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 2.0f, twoReal[1]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.75f, twoImaginary[1]);
    sig_FFT_destroy(&allocator, two);
}

void test_sig_FFT_inverse(void) {
    size_t length = 64;
    struct sig_FFT* fft = sig_FFT_new(&allocator, length, NULL);
    float_array_ptr real = sig_samples_new(&allocator, length, NULL);
    float_array_ptr imaginary = sig_samples_new(&allocator, length, NULL);
    sig_fillWithSilence(real, length);
    sig_fillWithSilence(imaginary, length);

    // A single bin becomes a complex exponential at its frequency.
    FLOAT_ARRAY(real)[2] = 1.0f;
    sig_FFT_inverse(fft, real, imaginary);
    for (size_t n = 0; n < length; n++) {
        float t = sig_TWOPI * 2.0f * (float) n / (float) length;
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, cosf(t), FLOAT_ARRAY(real)[n]);
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, sinf(t),
            FLOAT_ARRAY(imaginary)[n]);
    }

    // Transforming forward and then back multiplies the signal by the length.
    for (size_t n = 0; n < length; n++) {
        FLOAT_ARRAY(real)[n] = sinf((float) n * 0.37f) + 0.2f;
        FLOAT_ARRAY(imaginary)[n] = 0.0f;
    }
    sig_FFT_forward(fft, real, imaginary);
    sig_FFT_inverse(fft, real, imaginary);
    for (size_t n = 0; n < length; n++) {
        TEST_ASSERT_FLOAT_WITHIN(0.001f,
            (sinf((float) n * 0.37f) + 0.2f) * (float) length,
            FLOAT_ARRAY(real)[n]);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, FLOAT_ARRAY(imaginary)[n]);
    }

    sig_FFT_destroy(&allocator, fft);
}

// Calculates one bin of an unscaled Fourier transform, slowly but accurately. A
// direction of -1.0 is the forward transform, and 1.0 is the inverse.
void directTransformBin(const float* real, const float* imaginary,
    size_t length, size_t bin, double direction, double* binReal,
    double* binImaginary) {
    const double twoPi = 6.283185307179586;
    double sumReal = 0.0;
    double sumImaginary = 0.0;
    for (size_t n = 0; n < length; n++) {
        // The angle repeats every length samples. Wrapping it keeps it
        // accurate.
        double angle = direction * twoPi *
            (double) ((bin * n) % length) / (double) length;
        double c = cos(angle);
        double s = sin(angle);
        sumReal += (double) real[n] * c - (double) imaginary[n] * s;
        sumImaginary += (double) real[n] * s + (double) imaginary[n] * c;
    }
    *binReal = sumReal;
    *binImaginary = sumImaginary;
}

void test_sig_FFT_matchesDirectTransform(void) {
    size_t lengths[4] = {2, 8, 64, 1024};
    double directions[2] = {-1.0, 1.0};

    for (size_t i = 0; i < 4; i++) {
        size_t length = lengths[i];
        struct sig_FFT* fft = sig_FFT_new(&allocator, length, NULL);
        float_array_ptr input = sig_samples_new(&allocator, length * 2, NULL);
        float_array_ptr output = sig_samples_new(&allocator, length * 2, NULL);
        float* inputReal = FLOAT_ARRAY(input);
        float* inputImaginary = inputReal + length;
        float* outputReal = FLOAT_ARRAY(output);
        float* outputImaginary = outputReal + length;

        for (size_t d = 0; d < 2; d++) {
            for (size_t n = 0; n < length; n++) {
                inputReal[n] = sinf((float) n * 0.37f) + 0.2f;
                inputImaginary[n] = 0.5f * cosf((float) n * 1.13f) - 0.1f;
                outputReal[n] = inputReal[n];
                outputImaginary[n] = inputImaginary[n];
            }

            if (directions[d] < 0.0) {
                sig_FFT_forward(fft, outputReal, outputImaginary);
            } else {
                sig_FFT_inverse(fft, outputReal, outputImaginary);
            }

            double largest = 0.0;
            double largestError = 0.0;
            for (size_t k = 0; k < length; k++) {
                double expectedReal;
                double expectedImaginary;
                directTransformBin(inputReal, inputImaginary, length, k,
                    directions[d], &expectedReal, &expectedImaginary);
                double magnitude = hypot(expectedReal, expectedImaginary);
                double error = hypot((double) outputReal[k] - expectedReal,
                    (double) outputImaginary[k] - expectedImaginary);
                largest = magnitude > largest ? magnitude : largest;
                largestError = error > largestError ? error : largestError;
            }
            TEST_ASSERT_TRUE(largest > 0.0);
            TEST_ASSERT_TRUE_MESSAGE(largestError <= 1.0e-4 * largest,
                "the transform differs from the direct sum");
        }

        sig_FFT_destroy(&allocator, fft);
    }
}

void test_sig_FFT_rejectsInvalidLengths(void) {
    size_t invalidLengths[4] = {0, 3, 6, 1000};
    float cosines[500];
    float sines[500];

    for (size_t i = 0; i < 4; i++) {
        size_t length = invalidLengths[i];
        struct sig_Status status;
        sig_Status_init(&status);

        TEST_ASSERT_NULL(sig_FFT_new(&allocator, length, &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

        struct sig_FFT fft;
        sig_Status_reset(&status);
        sig_FFT_init(&fft, length, cosines, sines, &status);
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

        // A rejected FFT doesn't change its arrays.
        float real[8];
        float imaginary[8];
        for (size_t n = 0; n < 8; n++) {
            real[n] = (float) n + 1.0f;
            imaginary[n] = -(float) n;
        }
        sig_FFT_forward(&fft, real, imaginary);
        sig_FFT_inverse(&fft, real, imaginary);
        for (size_t n = 0; n < 8; n++) {
            TEST_ASSERT_EQUAL_FLOAT((float) n + 1.0f, real[n]);
            TEST_ASSERT_EQUAL_FLOAT(-(float) n, imaginary[n]);
        }
    }

    // A power of two is accepted.
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_FFT fft;
    sig_FFT_init(&fft, 8, cosines, sines, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
}

void test_sig_waveform_harmonicGain(void) {
    // A sine contains only its fundamental.
    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sig_waveform_harmonicGain(sig_StandardWaveform_SINE, 1));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_waveform_harmonicGain(sig_StandardWaveform_SINE, 2));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_waveform_harmonicGain(sig_StandardWaveform_SINE, 3));

    // Triangles contain only odd harmonics, falling by 1/k^2.
    TEST_ASSERT_EQUAL_FLOAT(8.0f / (sig_PI * sig_PI),
        sig_waveform_harmonicGain(sig_StandardWaveform_TRIANGLE, 1));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_waveform_harmonicGain(sig_StandardWaveform_TRIANGLE, 2));
    TEST_ASSERT_EQUAL_FLOAT(8.0f / (9.0f * sig_PI * sig_PI),
        sig_waveform_harmonicGain(sig_StandardWaveform_TRIANGLE, 3));

    // Rising saws contain every harmonic, falling by 1/k,
    // with negative sine gains.
    TEST_ASSERT_EQUAL_FLOAT(-2.0f / sig_PI,
        sig_waveform_harmonicGain(sig_StandardWaveform_SAW, 1));
    TEST_ASSERT_EQUAL_FLOAT(-1.0f / sig_PI,
        sig_waveform_harmonicGain(sig_StandardWaveform_SAW, 2));
    TEST_ASSERT_EQUAL_FLOAT(-2.0f / (3.0f * sig_PI),
        sig_waveform_harmonicGain(sig_StandardWaveform_SAW, 3));

    // Squares contain only odd harmonics, falling by 1/k.
    TEST_ASSERT_EQUAL_FLOAT(4.0f / sig_PI,
        sig_waveform_harmonicGain(sig_StandardWaveform_SQUARE, 1));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_waveform_harmonicGain(sig_StandardWaveform_SQUARE, 2));
    TEST_ASSERT_EQUAL_FLOAT(4.0f / (3.0f * sig_PI),
        sig_waveform_harmonicGain(sig_StandardWaveform_SQUARE, 3));

    // Reverse saws are inverted saws.
    for (size_t k = 1; k <= 3; k++) {
        TEST_ASSERT_EQUAL_FLOAT(
            -sig_waveform_harmonicGain(sig_StandardWaveform_SAW, k),
            sig_waveform_harmonicGain(sig_StandardWaveform_REVERSE_SAW, k));
    }
}

void test_sig_waveform_harmonicTaper(void) {
    // Without a taper, every harmonic keeps its full gain.
    for (size_t k = 1; k <= 3; k++) {
        TEST_ASSERT_EQUAL_FLOAT(1.0f,
            sig_waveform_harmonicTaper(sig_HarmonicTaper_NONE, k, 3));
    }

    // The Lanczos taper reduces higher harmonics more. The fundamental always
    // keeps its full gain.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sig_waveform_harmonicTaper(sig_HarmonicTaper_LANCZOS, 1, 3));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.7071068f,
        sig_waveform_harmonicTaper(sig_HarmonicTaper_LANCZOS, 2, 3));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.3333333f,
        sig_waveform_harmonicTaper(sig_HarmonicTaper_LANCZOS, 3, 3));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sig_waveform_harmonicTaper(sig_HarmonicTaper_LANCZOS, 1, 1));
}

void test_sig_STANDARD_WAVEFORMS(void) {
    // Each standard waveform pairs its naive generator
    // with the generator for its harmonic series.
    sig_waveform_generator generators[sig_StandardWaveform_COUNT] = {
        sig_waveform_sine,
        sig_waveform_triangle,
        sig_waveform_saw,
        sig_waveform_square,
        sig_waveform_reverseSaw
    };
    sig_waveform_harmonicGenerator harmonics[sig_StandardWaveform_COUNT] = {
        sig_waveform_sineHarmonicGain,
        sig_waveform_triangleHarmonicGain,
        sig_waveform_sawHarmonicGain,
        sig_waveform_squareHarmonicGain,
        sig_waveform_reverseSawHarmonicGain
    };

    for (size_t i = 0; i < sig_StandardWaveform_COUNT; i++) {
        TEST_ASSERT_TRUE(sig_STANDARD_WAVEFORMS[i].generate == generators[i]);
        TEST_ASSERT_TRUE(sig_STANDARD_WAVEFORMS[i].harmonic == harmonics[i]);
    }

    // Triangle harmonics are cosines; the others are sines.
    for (size_t i = 0; i < sig_StandardWaveform_COUNT; i++) {
        float expectedPhase = i == sig_StandardWaveform_TRIANGLE ?
            0.25f : 0.0f;
        TEST_ASSERT_EQUAL_FLOAT(expectedPhase,
            sig_STANDARD_WAVEFORMS[i].harmonicPhase);
    }
}

void test_sig_waveform_sinePhaseTriangle(void) {
    // Like a sine, the triangle starts at zero and peaks a quarter of the way
    // through the cycle.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_waveform_sinePhaseTriangle(0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f,
        sig_waveform_sinePhaseTriangle(sig_PI / 4.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sig_waveform_sinePhaseTriangle(sig_PI / 2.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_waveform_sinePhaseTriangle(sig_PI));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -1.0f,
        sig_waveform_sinePhaseTriangle(sig_PI * 1.5f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -0.5f,
        sig_waveform_sinePhaseTriangle(sig_PI * 1.75f));
}

void test_sig_waveform_sinePhaseSaw(void) {
    // Like a sine, the saw starts at zero and rises. It peaks halfway through
    // the cycle, then drops to its lowest value and rises back to zero.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, sig_waveform_sinePhaseSaw(0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f,
        sig_waveform_sinePhaseSaw(sig_PI / 2.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
        sig_waveform_sinePhaseSaw(sig_PI - 0.001f));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -1.0f,
        sig_waveform_sinePhaseSaw(sig_PI + 0.001f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -0.5f,
        sig_waveform_sinePhaseSaw(sig_PI * 1.5f));
}

void test_sig_waveform_sinePhaseHarmonicGain(void) {
    // The triangle has only odd harmonics. They fall by 1/k^2 and alternate in
    // sign.
    TEST_ASSERT_EQUAL_FLOAT(8.0f / (sig_PI * sig_PI),
        sig_waveform_sinePhaseTriangleHarmonicGain(1));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_waveform_sinePhaseTriangleHarmonicGain(2));
    TEST_ASSERT_EQUAL_FLOAT(-8.0f / (9.0f * sig_PI * sig_PI),
        sig_waveform_sinePhaseTriangleHarmonicGain(3));
    TEST_ASSERT_EQUAL_FLOAT(8.0f / (25.0f * sig_PI * sig_PI),
        sig_waveform_sinePhaseTriangleHarmonicGain(5));

    // The saw has every harmonic. They fall by 1/k and alternate in sign.
    TEST_ASSERT_EQUAL_FLOAT(2.0f / sig_PI,
        sig_waveform_sinePhaseSawHarmonicGain(1));
    TEST_ASSERT_EQUAL_FLOAT(-1.0f / sig_PI,
        sig_waveform_sinePhaseSawHarmonicGain(2));
    TEST_ASSERT_EQUAL_FLOAT(2.0f / (3.0f * sig_PI),
        sig_waveform_sinePhaseSawHarmonicGain(3));
}

void test_sig_SINE_PHASE_WAVEFORMS(void) {
    size_t numSamples = 4096;

    // The fundamental of each waveforms should be in phase with a sine.
    // It does not have a cosine component, and the sine component is positive.
    for (size_t i = 0; i < sig_StandardWaveform_COUNT; i++) {
        const struct sig_WaveformShape* shape = &sig_SINE_PHASE_WAVEFORMS[i];
        double sineComponent = 0.0;
        double cosineComponent = 0.0;
        for (size_t n = 0; n < numSamples; n++) {
            float phase = sig_TWOPI * (float) n / (float) numSamples;
            float sample = shape->generate(phase);
            sineComponent += sample * sinf(phase);
            cosineComponent += sample * cosf(phase);
        }

        TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f,
            (float) (2.0 * cosineComponent / (double) numSamples));
        TEST_ASSERT_TRUE(sineComponent > 0.0);
        TEST_ASSERT_TRUE(shape->harmonic(1) > 0.0f);
        TEST_ASSERT_EQUAL_FLOAT(0.0f, shape->harmonicPhase);
    }
}

struct sig_Buffer* newSineTable(size_t length) {
    struct sig_Buffer* sineTable = sig_Buffer_new(&allocator, length, NULL);
    sig_Buffer_fillWithWaveform(sineTable, sig_waveform_sine,
        (float) length, 0.0f, 1.0f);

    return sineTable;
}

bool isNearDiscontinuity(float phase) {
    float distance = 0.05f;
    return phase < distance || phase > 1.0f - distance ||
        fabsf(phase - 0.5f) < distance;
}

// Fills a table with each shape's harmonics, checking that it matches the
// shape's naive waveform.
void testAssertHarmonicsMatchWaveforms(const struct sig_WaveformShape* shapes,
    size_t numShapes) {
    size_t length = 4096;
    struct sig_FFT* fft = sig_FFT_new(&allocator, length, NULL);
    float_array_ptr imaginary = sig_samples_new(&allocator, length, NULL);
    struct sig_Buffer* table = sig_Buffer_new(&allocator, length, NULL);

    for (size_t waveform = 0; waveform < numShapes; waveform++) {
        sig_Buffer_fillWithHarmonics(table, fft, imaginary, &shapes[waveform],
            500, sig_HarmonicTaper_NONE);

        // Away from discontinuities, where band-limited waveforms ring,
        // the table should match the naive waveform.
        for (size_t i = 0; i < length; i++) {
            float phase = (float) i / (float) length;
            if (isNearDiscontinuity(phase)) {
                continue;
            }

            float expected = shapes[waveform].generate(phase * sig_TWOPI);
            TEST_ASSERT_FLOAT_WITHIN(0.01f, expected,
                FLOAT_ARRAY(table->samples)[i]);
        }
    }

    sig_Buffer_destroy(&allocator, table);
    allocator.impl->free(&allocator, imaginary);
    sig_FFT_destroy(&allocator, fft);
}

void test_sig_Buffer_fillWithHarmonics_matchesWaveforms(void) {
    testAssertHarmonicsMatchWaveforms(sig_STANDARD_WAVEFORMS,
        sig_StandardWaveform_COUNT);
}

void test_sig_Buffer_fillWithHarmonics_matchesSinePhaseWaveforms(void) {
    testAssertHarmonicsMatchWaveforms(sig_SINE_PHASE_WAVEFORMS,
        sig_StandardWaveform_COUNT);
}

void test_sig_Buffer_fillWithHarmonics_limitsHarmonics(void) {
    size_t length = 64;
    struct sig_FFT* fft = sig_FFT_new(&allocator, length, NULL);
    float_array_ptr imaginary = sig_samples_new(&allocator, length, NULL);
    struct sig_Buffer* limited = sig_Buffer_new(&allocator, length, NULL);
    struct sig_Buffer* expected = sig_Buffer_new(&allocator, length, NULL);
    const struct sig_WaveformShape* saw =
        &sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SAW];

    // A 64-sample table can contain up to 31 harmonics without aliasing.
    sig_Buffer_fillWithHarmonics(expected, fft, imaginary, saw, 31,
        sig_HarmonicTaper_LANCZOS);
    sig_Buffer_fillWithHarmonics(limited, fft, imaginary, saw, 1000,
        sig_HarmonicTaper_LANCZOS);

    TEST_ASSERT_EQUAL_FLOAT_ARRAY(FLOAT_ARRAY(expected->samples),
        FLOAT_ARRAY(limited->samples), length);

    sig_Buffer_destroy(&allocator, limited);
    sig_Buffer_destroy(&allocator, expected);
    allocator.impl->free(&allocator, imaginary);
    sig_FFT_destroy(&allocator, fft);
}

float maxSample(float* samples, size_t length) {
    float max = samples[0];
    for (size_t i = 1; i < length; i++) {
        if (samples[i] > max) {
            max = samples[i];
        }
    }

    return max;
}

void test_sig_Buffer_fillWithHarmonics_lanczosLimitsOvershoot(void) {
    size_t length = 4096;
    struct sig_FFT* fft = sig_FFT_new(&allocator, length, NULL);
    float_array_ptr imaginary = sig_samples_new(&allocator, length, NULL);
    struct sig_Buffer* table = sig_Buffer_new(&allocator, length, NULL);

    // Without a taper, a square overshoots each jump of 2.0
    // by about 9%, peaking near 1.18.
    sig_Buffer_fillWithHarmonics(table, fft, imaginary,
        &sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SQUARE], 64,
        sig_HarmonicTaper_NONE);
    TEST_ASSERT_TRUE(maxSample(table->samples, length) > 1.15f);

    // Lanczos sigma factors reduce the overshoot to about 1.2%.
    sig_Buffer_fillWithHarmonics(table, fft, imaginary,
        &sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SQUARE], 64,
        sig_HarmonicTaper_LANCZOS);
    TEST_ASSERT_TRUE(maxSample(table->samples, length) < 1.03f);

    sig_Buffer_destroy(&allocator, table);
    allocator.impl->free(&allocator, imaginary);
    sig_FFT_destroy(&allocator, fft);
}

// Measures the amplitude of one harmonic of a single-cycle table
// using a single bin of a discrete Fourier transform.
// Sums are accumulated in double precision so that the measurement
// can resolve components far quieter than the signal.
double harmonicAmplitude(float* samples, size_t length, size_t harmonic) {
    double re = 0.0;
    double im = 0.0;
    for (size_t i = 0; i < length; i++) {
        double angle = 6.283185307179586 *
            (double) ((harmonic * i) % length) / (double) length;
        re += samples[i] * cos(angle);
        im += samples[i] * sin(angle);
    }

    return 2.0 * sqrt(re * re + im * im) / (double) length;
}

void test_sig_Buffer_fillWithHarmonics_isBandlimited(void) {
    size_t length = 4096;
    size_t numHarmonics = 20;
    struct sig_FFT* fft = sig_FFT_new(&allocator, length, NULL);
    float_array_ptr imaginary = sig_samples_new(&allocator, length, NULL);
    struct sig_Buffer* table = sig_Buffer_new(&allocator, length, NULL);
    enum sig_HarmonicTaper tapers[2] = {
        sig_HarmonicTaper_NONE,
        sig_HarmonicTaper_LANCZOS
    };

    for (size_t i = 0; i < 2; i++) {
        sig_Buffer_fillWithHarmonics(table, fft, imaginary,
            &sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SAW], numHarmonics,
            tapers[i]);

        // The highest harmonic is present, weighted by the taper.
        float expected = 2.0f / (sig_PI * numHarmonics) *
            sig_waveform_harmonicTaper(tapers[i], numHarmonics,
                numHarmonics);
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, expected,
            harmonicAmplitude(table->samples, length, numHarmonics));

        for (size_t harmonic = numHarmonics + 1; harmonic < length / 2;
            harmonic++) {
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                harmonicAmplitude(table->samples, length, harmonic));
        }
    }

    sig_Buffer_destroy(&allocator, table);
    allocator.impl->free(&allocator, imaginary);
    sig_FFT_destroy(&allocator, fft);
}

// Creates a bank whose tables each contain a single value,
// ten times their index, so the table being read is easy to identify.
struct sig_WavetableBank* newConstantWavetableBank(size_t numTables) {
    struct sig_WavetableBank* bank = sig_WavetableBank_new(&allocator,
        numTables, 16, NULL);
    for (size_t i = 0; i < numTables; i++) {
        sig_Buffer_fillWithValue(bank->waves[i], (float) i * 10.0f);
    }

    return bank;
}

void test_sig_WavetableBank_readLinearAtPhase_wrapsTableIndex(void) {
    struct sig_WavetableBank* bank = newConstantWavetableBank(4);
    float phase = 0.3f;

    // Indices within the bank crossfade between neighbouring tables.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 15.0f,
        sig_WavetableBank_readLinearAtPhase(bank, 1.5f, phase));

    // The last table crossfades back into the first.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 15.0f,
        sig_WavetableBank_readLinearAtPhase(bank, 3.5f, phase));

    // Indices beyond the end wrap around to the start.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_WavetableBank_readLinearAtPhase(bank, 4.0f, phase));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 12.5f,
        sig_WavetableBank_readLinearAtPhase(bank, 5.25f, phase));

    // Negative indices wrap around to the end.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 30.0f,
        sig_WavetableBank_readLinearAtPhase(bank, -1.0f, phase));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 15.0f,
        sig_WavetableBank_readLinearAtPhase(bank, -0.5f, phase));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 22.5f,
        sig_WavetableBank_readLinearAtPhase(bank, -4.75f, phase));

    // Tiny negative indices, which round to the length of the bank
    // when wrapped, read the first table.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_WavetableBank_readLinearAtPhase(bank, -1.0e-9f, phase));

    sig_WavetableBank_destroy(&allocator, bank);
}

void test_sig_WavetableBank_init(void) {
    // The caller allocates the tables.
    float ones[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    float threes[4] = {3.0f, 3.0f, 3.0f, 3.0f};
    struct sig_Buffer first = {.length = 4, .samples = ones};
    struct sig_Buffer second = {.length = 4, .samples = threes};
    struct sig_Buffer* waves[2] = {&first, &second};
    struct sig_WavetableBank bank;
    sig_WavetableBank_init(&bank, waves, 2);

    TEST_ASSERT_EQUAL_FLOAT(1.0f,
        sig_WavetableBank_readLinearAtPhase(&bank, 0.0f, 0.25f));
    TEST_ASSERT_EQUAL_FLOAT(2.0f,
        sig_WavetableBank_readLinearAtPhase(&bank, 0.5f, 0.25f));
    TEST_ASSERT_EQUAL_FLOAT(3.0f,
        sig_WavetableBank_readLinearAtPhase(&bank, 1.0f, 0.25f));
}

void test_sig_osc_WavetableBank_tableIndexIsCyclic(void) {
    struct sig_WavetableBank* bank = newConstantWavetableBank(4);
    struct sig_osc_WavetableBank osc;
    sig_osc_WavetableBank_init(&osc, bank);
    float eoc = 0.0f;

    // Each table occupies an equal share of one cycle of the index,
    // and the last table crossfades back into the first.
    float tableIndices[9] = {
        0.0f, 0.25f, 0.5f, 0.75f, 0.875f, 1.0f, 1.25f, -0.25f, -0.125f
    };
    float expected[9] = {
        0.0f, 10.0f, 20.0f, 30.0f, 15.0f, 0.0f, 10.0f, 30.0f, 15.0f
    };

    for (size_t i = 0; i < 9; i++) {
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, expected[i],
            sig_osc_WavetableBank_generate(&osc, 440.0f, 0.0f,
                tableIndices[i], 44100.0f, &eoc));
    }

    sig_WavetableBank_destroy(&allocator, bank);
}

void test_sig_osc_WavetableBank_tableIndex(void) {
    struct sig_WavetableBank* bank = newConstantWavetableBank(4);
    struct sig_osc_WavetableBank osc;
    sig_osc_WavetableBank_init(&osc, bank);
    float eoc = 0.0f;

    // Each table's index reads exactly that table,
    // including the last, which does not wrap back to the first.
    for (size_t table = 0; table < 4; table++) {
        float tableIndex = sig_osc_WavetableBank_tableIndex(table, 4);
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, (float) table * 10.0f,
            sig_osc_WavetableBank_generate(&osc, 440.0f, 0.0f, tableIndex,
                44100.0f, &eoc));
    }

    sig_WavetableBank_destroy(&allocator, bank);
}

size_t highestHarmonic(float* samples, size_t length) {
    size_t highest = 0;
    for (size_t harmonic = 1; harmonic < length / 2; harmonic++) {
        if (harmonicAmplitude(samples, length, harmonic) > 0.0001f) {
            highest = harmonic;
        }
    }

    return highest;
}

struct sig_AdditiveWavetableBank* newStandardWavetableBank(size_t numLevels,
    size_t tableLength, float lowestFrequency, float maxHarmonicFrequency,
    enum sig_HarmonicTaper taper) {
    return sig_AdditiveWavetableBank_new(&allocator, sig_STANDARD_WAVEFORMS,
        sig_StandardWaveform_COUNT, numLevels, tableLength, lowestFrequency,
        maxHarmonicFrequency, taper, NULL);
}

void test_sig_AdditiveWavetableBank_harmonicsStayBelowMax(void) {
    size_t numLevels = 6;
    size_t tableLength = 2048;
    float lowestFrequency = 20.0f;
    float maxHarmonicFrequency = 2000.0f;
    struct sig_AdditiveWavetableBank* bank =
        newStandardWavetableBank(numLevels, tableLength,
            lowestFrequency, maxHarmonicFrequency, sig_HarmonicTaper_NONE);

    for (size_t level = 0; level < numLevels; level++) {
        float topOfOctave = lowestFrequency * powf(2.0f, (float) level + 1);
        size_t expectedHarmonics = (size_t) (maxHarmonicFrequency /
            topOfOctave);
        if (expectedHarmonics < 1) {
            expectedHarmonics = 1;
        }

        // Each level contains as many harmonics as fit below the maximum
        // at the top of its octave, and always at least the fundamental.
        struct sig_Buffer* saw =
            bank->levels[level]->waves[sig_StandardWaveform_SAW];
        TEST_ASSERT_EQUAL_size_t(expectedHarmonics,
            highestHarmonic(saw->samples, tableLength));

        struct sig_Buffer* sine =
            bank->levels[level]->waves[sig_StandardWaveform_SINE];
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
            harmonicAmplitude(sine->samples, tableLength, 1));
        TEST_ASSERT_EQUAL_size_t(1,
            highestHarmonic(sine->samples, tableLength));
    }

    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_AdditiveWavetableBank_rejectsInvalidTableLength(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    struct sig_AdditiveWavetableBank* bank = sig_AdditiveWavetableBank_new(
        &allocator, sig_STANDARD_WAVEFORMS, sig_StandardWaveform_COUNT, 4,
        1000, 20.0f, 2000.0f, sig_HarmonicTaper_NONE, &status);

    TEST_ASSERT_NULL(bank);
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    // A power of two is accepted.
    sig_Status_reset(&status);
    bank = sig_AdditiveWavetableBank_new(&allocator, sig_STANDARD_WAVEFORMS,
        sig_StandardWaveform_COUNT, 4, 1024, 20.0f, 2000.0f,
        sig_HarmonicTaper_NONE, &status);

    TEST_ASSERT_NOT_NULL(bank);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);

    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

// A custom shape that contains only its second harmonic.
float secondHarmonicGenerate(float phase) {
    return sinf(2.0f * phase);
}

float secondHarmonicGain(size_t harmonic) {
    return harmonic == 2 ? 1.0f : 0.0f;
}

void test_sig_AdditiveWavetableBank_init(void) {
    // The tables should be the same as the ones generated by
    // sig_AdditiveWavetableBank_new().
    enum { NUM_LEVELS = 2, NUM_SHAPES = sig_StandardWaveform_COUNT,
        TABLE_LENGTH = 64 };
    static float samples[NUM_LEVELS][NUM_SHAPES][TABLE_LENGTH];
    struct sig_Buffer buffers[NUM_LEVELS][NUM_SHAPES];
    struct sig_Buffer* waves[NUM_LEVELS][NUM_SHAPES];
    struct sig_WavetableBank banks[NUM_LEVELS];
    struct sig_WavetableBank* levels[NUM_LEVELS];
    for (size_t level = 0; level < NUM_LEVELS; level++) {
        for (size_t shape = 0; shape < NUM_SHAPES; shape++) {
            buffers[level][shape].length = TABLE_LENGTH;
            buffers[level][shape].samples = samples[level][shape];
            waves[level][shape] = &buffers[level][shape];
        }
        sig_WavetableBank_init(&banks[level], waves[level], NUM_SHAPES);
        levels[level] = &banks[level];
    }

    struct sig_Status status;
    sig_Status_init(&status);
    float cosines[TABLE_LENGTH / 2];
    float sines[TABLE_LENGTH / 2];
    float imaginary[TABLE_LENGTH];
    struct sig_FFT fft;
    sig_FFT_init(&fft, TABLE_LENGTH, cosines, sines, &status);

    struct sig_AdditiveWavetableBank bank;
    sig_AdditiveWavetableBank_init(&bank, sig_STANDARD_WAVEFORMS, NUM_SHAPES,
        levels, NUM_LEVELS, TABLE_LENGTH, 100.0f, 2000.0f,
        sig_HarmonicTaper_LANCZOS, &fft, imaginary, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);

    struct sig_AdditiveWavetableBank* expected = newStandardWavetableBank(
        NUM_LEVELS, TABLE_LENGTH, 100.0f, 2000.0f, sig_HarmonicTaper_LANCZOS);
    for (size_t level = 0; level < NUM_LEVELS; level++) {
        for (size_t shape = 0; shape < NUM_SHAPES; shape++) {
            TEST_ASSERT_EQUAL_FLOAT_ARRAY(
                FLOAT_ARRAY(expected->levels[level]->waves[shape]->samples),
                samples[level][shape], TABLE_LENGTH);
        }
    }
    sig_AdditiveWavetableBank_destroy(&allocator, expected);

    // The table length must be a power of two.
    sig_Status_reset(&status);
    sig_AdditiveWavetableBank_init(&bank, sig_STANDARD_WAVEFORMS, NUM_SHAPES,
        levels, NUM_LEVELS, 63, 100.0f, 2000.0f, sig_HarmonicTaper_LANCZOS,
        &fft, imaginary, &status);
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
}

void test_sig_AdditiveWavetableBank_customShapes(void) {
    size_t numLevels = 4;
    size_t tableLength = 2048;
    struct sig_WaveformShape shapes[2] = {
        sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SINE],
        {
            .generate = secondHarmonicGenerate,
            .harmonic = secondHarmonicGain,
            .harmonicPhase = 0.0f
        }
    };
    struct sig_AdditiveWavetableBank* bank = sig_AdditiveWavetableBank_new(
        &allocator, shapes, 2, numLevels, tableLength, 20.0f, 2000.0f,
        sig_HarmonicTaper_NONE, NULL);

    // Each level contains one table for each shape.
    for (size_t level = 0; level < numLevels; level++) {
        TEST_ASSERT_EQUAL_size_t(2, bank->levels[level]->length);
    }

    // The custom shape's table contains only its second harmonic.
    struct sig_Buffer* custom = bank->levels[0]->waves[1];
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        harmonicAmplitude(custom->samples, tableLength, 2));
    TEST_ASSERT_EQUAL_size_t(2, highestHarmonic(custom->samples, tableLength));

    // The oscillator divides each cycle of its table index between the
    // bank's shapes, so an index of 0.5 reads the custom shape.
    for (size_t i = 0; i < 16; i++) {
        float phase = (float) i / 16.0f;
        struct sig_osc_AdditiveWavetableBank osc;
        sig_osc_AdditiveWavetableBank_init(&osc, bank);
        float eoc = 0.0f;
        float sample = sig_osc_AdditiveWavetableBank_generate(&osc, 100.0f,
            phase, 0.5f, 44100.0f, &eoc);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, secondHarmonicGenerate(
            phase * sig_TWOPI), sample);
    }

    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_AdditiveWavetableBank_tapersEachLevel(void) {
    size_t numLevels = 6;
    size_t tableLength = 2048;
    struct sig_AdditiveWavetableBank* untapered =
        newStandardWavetableBank(numLevels, tableLength,
            20.0f, 2000.0f, sig_HarmonicTaper_NONE);
    struct sig_AdditiveWavetableBank* tapered =
        newStandardWavetableBank(numLevels, tableLength,
            20.0f, 2000.0f, sig_HarmonicTaper_LANCZOS);

    // The lowest level's untapered square shows the full overshoot.
    TEST_ASSERT_TRUE(maxSample(
        untapered->levels[0]->waves[sig_StandardWaveform_SQUARE]->samples,
        tableLength) > 1.15f);

    // Tapering reduces the overshoot. Levels with only a few harmonics are
    // mostly the fundamental, which peaks at 4/pi.
    for (size_t level = 0; level < numLevels; level++) {
        float peak = maxSample(
            tapered->levels[level]->waves[sig_StandardWaveform_SQUARE]->samples,
            tableLength);
        if (sig_AdditiveWavetableBank_numHarmonics(tapered, level) >= 20) {
            TEST_ASSERT_TRUE(peak < 1.03f);
        }
        TEST_ASSERT_TRUE(peak <= 4.0f / sig_PI + 0.001f);
    }

    sig_AdditiveWavetableBank_destroy(&allocator, tapered);
    sig_AdditiveWavetableBank_destroy(&allocator, untapered);
}

void test_sig_AdditiveWavetableBank_levelForFrequency(void) {
    struct sig_AdditiveWavetableBank* bank =
        newStandardWavetableBank(6, 256, 20.0f, 2000.0f,
            sig_HarmonicTaper_NONE);

    // Each octave above the lowest frequency is one level higher.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_AdditiveWavetableBank_levelForFrequency(bank, 20.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sig_AdditiveWavetableBank_levelForFrequency(bank, 40.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 3.0f,
        sig_AdditiveWavetableBank_levelForFrequency(bank, 160.0f));

    // Frequencies within an octave fall between levels.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 2.5f,
        sig_AdditiveWavetableBank_levelForFrequency(bank,
            20.0f * powf(2.0f, 2.5f)));

    // Negative frequencies use the level of their magnitude.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sig_AdditiveWavetableBank_levelForFrequency(bank, -40.0f));

    // Frequencies outside the bank use the nearest level.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_AdditiveWavetableBank_levelForFrequency(bank, 5.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_AdditiveWavetableBank_levelForFrequency(bank, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 5.0f,
        sig_AdditiveWavetableBank_levelForFrequency(bank, 20000.0f));

    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_AdditiveWavetableBank_readLinearAtPhase(void) {
    struct sig_AdditiveWavetableBank* bank =
        newStandardWavetableBank(6, 2048, 20.0f, 2000.0f,
            sig_HarmonicTaper_NONE);
    float sawIdx = (float) sig_StandardWaveform_SAW;

    for (size_t i = 0; i < 64; i++) {
        float phase = (float) i / 64.0f;
        float levelTwo = sig_WavetableBank_readLinearAtPhase(
            bank->levels[2], sawIdx, phase);
        float levelThree = sig_WavetableBank_readLinearAtPhase(
            bank->levels[3], sawIdx, phase);
        float levelFive = sig_WavetableBank_readLinearAtPhase(
            bank->levels[5], sawIdx, phase);

        // Whole levels read from a single octave's tables.
        TEST_ASSERT_FLOAT_WITHIN(0.00001f, levelTwo,
            sig_AdditiveWavetableBank_readLinearAtPhase(bank, 2.0f,
                sawIdx, phase));

        // Fractional levels crossfade between neighbouring octaves.
        TEST_ASSERT_FLOAT_WITHIN(0.00001f,
            levelTwo * 0.75f + levelThree * 0.25f,
            sig_AdditiveWavetableBank_readLinearAtPhase(bank, 2.25f,
                sawIdx, phase));

        // The highest level has no neighbour above it.
        TEST_ASSERT_FLOAT_WITHIN(0.00001f, levelFive,
            sig_AdditiveWavetableBank_readLinearAtPhase(bank, 5.0f,
                sawIdx, phase));
    }

    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_osc_AdditiveWavetableBank_sine(void) {
    float sampleRate = 44100.0f;
    float frequency = 440.0f;
    struct sig_AdditiveWavetableBank* bank =
        newStandardWavetableBank(10, 4096, 20.0f,
            20000.0f, sig_HarmonicTaper_NONE);
    struct sig_osc_AdditiveWavetableBank osc;
    sig_osc_AdditiveWavetableBank_init(&osc, bank);

    float eoc = 0.0f;
    for (size_t i = 0; i < 256; i++) {
        float expected = sinf(sig_TWOPI * frequency * (float) i / sampleRate);
        float actual = sig_osc_AdditiveWavetableBank_generate(&osc,
            frequency, 0.0f, 0.0f, sampleRate, &eoc);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, expected, actual);
    }

    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

// Measures the power of a periodic signal that is not at its harmonics,
// relative to the power at its harmonics, in dB.
// The signal must contain exactly numCycles cycles of its fundamental.
float aliasedPowerRatio(float* samples, size_t length, size_t numCycles) {
    double totalPower = 0.0;
    for (size_t i = 0; i < length; i++) {
        totalPower += (double) samples[i] * (double) samples[i];
    }
    totalPower /= (double) length;

    double harmonicPower = 0.0;
    for (size_t harmonic = 1; harmonic * numCycles < length / 2;
        harmonic++) {
        double amplitude = harmonicAmplitude(samples, length,
            harmonic * numCycles);
        harmonicPower += amplitude * amplitude / 2.0;
    }

    return (float) (10.0 * log10((totalPower - harmonicPower) /
        harmonicPower));
}

void test_sig_osc_AdditiveWavetableBank_aliasesLess(void) {
    float sampleRate = 44100.0f;
    size_t length = 4410;
    size_t numCycles = 123;
    float frequency = (float) numCycles * sampleRate / (float) length;
    float* bandlimited = (float*) allocator.impl->malloc(&allocator,
        sizeof(float) * length);
    float* naive = (float*) allocator.impl->malloc(&allocator,
        sizeof(float) * length);
    float sawIdx = sig_osc_WavetableBank_tableIndex(sig_StandardWaveform_SAW,
        sig_StandardWaveform_COUNT);
    float eoc = 0.0f;

    struct sig_AdditiveWavetableBank* bank =
        newStandardWavetableBank(10, 2048, 20.0f,
            20000.0f, sig_HarmonicTaper_NONE);
    struct sig_osc_AdditiveWavetableBank bandlimitedOsc;
    sig_osc_AdditiveWavetableBank_init(&bandlimitedOsc, bank);

    struct sig_WavetableBank* naiveBank = sig_WavetableBank_new(&allocator,
        sig_StandardWaveform_COUNT, 2048, NULL);
    for (size_t waveform = 0; waveform < sig_StandardWaveform_COUNT; waveform++) {
        sig_Buffer_fillWithWaveform(naiveBank->waves[waveform],
            sig_STANDARD_WAVEFORMS[waveform].generate, 2048.0f, 0.0f, 1.0f);
    }
    struct sig_osc_WavetableBank naiveOsc;
    sig_osc_WavetableBank_init(&naiveOsc, naiveBank);

    for (size_t i = 0; i < length; i++) {
        bandlimited[i] = sig_osc_AdditiveWavetableBank_generate(
            &bandlimitedOsc, frequency, 0.0f, sawIdx, sampleRate, &eoc);
        naive[i] = sig_osc_WavetableBank_generate(&naiveOsc, frequency,
            0.0f, sawIdx, sampleRate, &eoc);
    }

    float bandlimitedAliasing = aliasedPowerRatio(bandlimited, length,
        numCycles);
    float naiveAliasing = aliasedPowerRatio(naive, length, numCycles);
    char message[96];
    snprintf(message, sizeof(message),
        "Band-limited aliasing was %.1f dB; naive aliasing was %.1f dB.",
        bandlimitedAliasing, naiveAliasing);
    TEST_ASSERT_TRUE_MESSAGE(bandlimitedAliasing < -60.0f, message);
    TEST_ASSERT_TRUE_MESSAGE(bandlimitedAliasing < naiveAliasing - 30.0f,
        message);

    sig_WavetableBank_destroy(&allocator, naiveBank);
    sig_AdditiveWavetableBank_destroy(&allocator, bank);
    allocator.impl->free(&allocator, naive);
    allocator.impl->free(&allocator, bandlimited);
}

// Generates the first sample of a new band-limited oscillator,
// read at the specified phase.
float firstBandlimitedSample(struct sig_AdditiveWavetableBank* bank,
    float tableIndex, float phase) {
    struct sig_osc_AdditiveWavetableBank osc;
    sig_osc_AdditiveWavetableBank_init(&osc, bank);
    float eoc = 0.0f;

    return sig_osc_AdditiveWavetableBank_generate(&osc, 100.0f, phase,
        tableIndex, 44100.0f, &eoc);
}

void test_sig_osc_AdditiveWavetableBank_tableIndexIsCyclic(void) {
    struct sig_AdditiveWavetableBank* bank =
        newStandardWavetableBank(6, 2048, 20.0f, 2000.0f,
            sig_HarmonicTaper_NONE);
    float tableIndices[3] = {0.0f, 0.3f, 0.9f};

    for (size_t i = 0; i < 64; i++) {
        float phase = (float) i / 64.0f;

        // Shifting the index by whole cycles reads the same waveform.
        for (size_t j = 0; j < 3; j++) {
            float sample = firstBandlimitedSample(bank, tableIndices[j],
                phase);
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, sample,
                firstBandlimitedSample(bank, tableIndices[j] + 1.0f, phase));
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, sample,
                firstBandlimitedSample(bank, tableIndices[j] - 1.0f, phase));
        }

        // The last waveform crossfades back into the first.
        float reverseSaw = firstBandlimitedSample(bank,
            sig_osc_WavetableBank_tableIndex(sig_StandardWaveform_REVERSE_SAW,
                sig_StandardWaveform_COUNT), phase);
        float sine = firstBandlimitedSample(bank, 0.0f, phase);
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, (reverseSaw + sine) / 2.0f,
            firstBandlimitedSample(bank, 0.9f, phase));
    }

    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_dsp_AdditiveWavetableBankOscillator(void) {
    float sampleRate = audioSettings->sampleRate;
    size_t blockSize = audioSettings->blockSize;
    float frequency = 440.0f;
    struct sig_AdditiveWavetableBank* bank =
        newStandardWavetableBank(10, 4096, 20.0f,
            20000.0f, sig_HarmonicTaper_NONE);

    struct sig_dsp_AdditiveWavetableBankOscillator* osc =
        sig_dsp_AdditiveWavetableBankOscillator_new(&allocator, context, NULL);
    osc->wavetables = bank;
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);
    osc->inputs.mul = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    osc->inputs.add = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.25f, NULL);

    // The output is a scaled and offset sine,
    // whose phase continues across blocks.
    for (size_t block = 0; block < 2; block++) {
        osc->signal.generate(osc);
        for (size_t i = 0; i < blockSize; i++) {
            float t = (float) (block * blockSize + i) / sampleRate;
            float expected = 0.5f * sinf(sig_TWOPI * frequency * t) + 0.25f;
            TEST_ASSERT_FLOAT_WITHIN(0.001f, expected,
                FLOAT_ARRAY(osc->outputs.main)[i]);
        }
    }

    sig_dsp_AdditiveWavetableBankOscillator_destroy(&allocator, osc);
    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_Buffer(void) {
    size_t len = 1024;
    struct sig_Buffer* b = sig_Buffer_new(&allocator, len, NULL);
    TEST_ASSERT_EQUAL_size_t_MESSAGE(len, b->length,
        "The buffer should be initialized with the correct length");

    float fillVal = 1.0f;
    sig_Buffer_fillWithValue(b, fillVal);
    testAssertBufferContainsValueOnly(&allocator, fillVal, b->samples,
        b->length);

    sig_Buffer_fillWithSilence(b);
    testAssertBufferContainsValueOnly(&allocator, 0.0f, b->samples, b->length);

    sig_Buffer_destroy(&allocator, b);
}

float fillWithIndices(size_t i, float_array_ptr array) {
    return (float) i;
}

void test_sig_BufferView(void) {
    size_t superLen = 1024;
    size_t viewLen = 256;
    size_t viewStart = 256;

    struct sig_Buffer* b = sig_Buffer_new(&allocator, superLen, NULL);
    sig_Buffer_fill(b, fillWithIndices);

    struct sig_Buffer* expectedViewContents =
        sig_Buffer_new(&allocator, viewLen, NULL);
    for (size_t i = 0; i < expectedViewContents->length; i++) {
        FLOAT_ARRAY(expectedViewContents->samples)[i] =
            (float) i + viewStart;
    }

    struct sig_Buffer* view = sig_BufferView_new(&allocator,
        b, viewStart, viewLen, NULL);

    TEST_ASSERT_EQUAL_size_t_MESSAGE(viewLen, view->length,
        "The BufferView should have the correct length.");

    TEST_ASSERT_EQUAL_FLOAT_ARRAY_MESSAGE(
        expectedViewContents->samples,
        view->samples,
        viewLen,
        "The subarray should contain the correct values.");
}

void test_sig_mix_linearXFade(void) {
    float left = 0.66f;
    float right = 0.45f;
    float mix = -1.0f;
    float expected = left;
    float actual = sig_mix_linearXFade(left, right, mix);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(expected, actual, "Left signal only.");

    mix = 1.0f;
    expected = right;
    actual = sig_mix_linearXFade(left, right, mix);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(expected, actual, "Right signal only.");

    mix = 0.0f;
    expected = 0.555f;
    actual = sig_mix_linearXFade(left, right, mix);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(expected, actual,
        "Both signals mixed evenly.");

    mix = -0.25f;
    expected = 0.58125f;
    actual = sig_mix_linearXFade(left, right, mix);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(expected, actual,
        "25 percent to the left.");

    left = 0.001f;
    right = 0.01f;
    mix = -0.5f;
    expected = 0.00325f;
    actual = sig_mix_linearXFade(left, right, mix);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(expected, actual,
        "50 percent to the left.");

    mix = 0.5f;
    expected = 0.00775f;
    actual = sig_mix_linearXFade(left, right, mix);
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(expected, actual,
        "50 percent to the left.");
}

void test_sig_DelayLine_linearComb_fractionalDelay(void) {
    // A delay of 1.5 samples with no feedback should split an impulse
    // evenly between the one- and two-sample delayed outputs.
    struct sig_DelayLine* delayLine = sig_DelayLine_new(&allocator, 8, NULL);
    float impulse[5] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    float expected[5] = {0.0f, 0.5f, 0.5f, 0.0f, 0.0f};
    float actual[5];

    for (size_t i = 0; i < 5; i++) {
        actual[i] = sig_DelayLine_linearComb(delayLine, impulse[i],
            1.5f, 0.0f);
    }

    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, actual, 5);

    sig_DelayLine_destroy(&allocator, delayLine);
}

void test_sig_DelayLine_linearComb_feedback(void) {
    // A two-sample delay with a feedback gain of 0.5 should repeat
    // an impulse every two samples, halving it on each repetition.
    struct sig_DelayLine* delayLine = sig_DelayLine_new(&allocator, 8, NULL);
    float impulse[7] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    float expected[7] = {0.0f, 0.0f, 1.0f, 0.0f, 0.5f, 0.0f, 0.25f};
    float actual[7];

    for (size_t i = 0; i < 7; i++) {
        actual[i] = sig_DelayLine_linearComb(delayLine, impulse[i],
            2.0f, 0.5f);
    }

    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, actual, 7);

    sig_DelayLine_destroy(&allocator, delayLine);
}

void test_sig_DelayLine_cubicReadAt_interpolatesSamples(void) {
    struct sig_DelayLine* delayLine = sig_DelayLine_new(&allocator, 8, NULL);
    sig_DelayLine_write(delayLine, 1.0f);
    sig_DelayLine_write(delayLine, 0.0f);
    sig_DelayLine_write(delayLine, 0.0f);

    TEST_ASSERT_EQUAL_FLOAT(-0.0625f, sig_DelayLine_cubicReadAt(delayLine,
        1.5f));
    TEST_ASSERT_EQUAL_FLOAT(0.5625f, sig_DelayLine_cubicReadAt(delayLine,
        2.5f));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, sig_DelayLine_cubicReadAt(delayLine, 3.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.5625f, sig_DelayLine_cubicReadAt(delayLine,
        3.5f));
    TEST_ASSERT_EQUAL_FLOAT(-0.0625f, sig_DelayLine_cubicReadAt(delayLine,
        4.5f));
}

struct sig_DelayLine* newFullDelayLine(float oldest, float newest) {
    struct sig_DelayLine* delayLine = sig_DelayLine_new(&allocator, 8, NULL);
    sig_DelayLine_write(delayLine, oldest);
    for (size_t i = 0; i < 6; i++) {
        sig_DelayLine_write(delayLine, 1.0f);
    }
    sig_DelayLine_write(delayLine, newest);

    return delayLine;
}

void test_sig_DelayLine_cubicReadAt_doesNotReadOldestForShortDelays(void) {
    struct sig_DelayLine* delayLine = newFullDelayLine(100.0f, 3.0f);

    TEST_ASSERT_EQUAL_FLOAT(2.0f, sig_DelayLine_cubicReadAt(delayLine, 1.5f));
    TEST_ASSERT_EQUAL_FLOAT(3.0f, sig_DelayLine_cubicReadAt(delayLine, 0.5f));
}

void test_sig_DelayLine_cubicReadAt_doesNotReadNewestForLongDelays(void) {
    struct sig_DelayLine* delayLine = newFullDelayLine(1.0f, 100.0f);

    TEST_ASSERT_EQUAL_FLOAT(1.0f, sig_DelayLine_cubicReadAt(delayLine, 7.5f));
}

void test_sig_DelayLine_linearReadAt_doesNotReadOldestForShortDelays(void) {
    struct sig_DelayLine* delayLine = newFullDelayLine(100.0f, 3.0f);

    TEST_ASSERT_EQUAL_FLOAT(3.0f, sig_DelayLine_linearReadAt(delayLine, 0.5f));
}

void test_sig_DelayLine_allpassReadAt_doesNotReadOldestForShortDelays(void) {
    struct sig_DelayLine* delayLine = newFullDelayLine(100.0f, 3.0f);

    TEST_ASSERT_EQUAL_FLOAT(3.0f, sig_DelayLine_allpassReadAt(delayLine, 0.5f,
        1.0f));
}

void test_sig_DelayLine_readAt_doesNotReadOldestWithoutDelay(void) {
    struct sig_DelayLine* delayLine = newFullDelayLine(100.0f, 3.0f);

    TEST_ASSERT_EQUAL_FLOAT(3.0f, sig_DelayLine_readAt(delayLine, 0));
}

void test_sig_dsp_Value(void) {
    struct sig_dsp_Value* value = sig_dsp_Value_new(&allocator, context, NULL);
    value->parameters.value = 123.45f;

    // Output should contain the value parameter.
    value->signal.generate(value);
    testAssertBufferContainsValueOnly(&allocator,
        123.45f, value->outputs.main, audioSettings->blockSize);

    // Output should contain the updated value parameter.
    value->parameters.value = 1.111f;
    value->signal.generate(value);
    testAssertBufferContainsValueOnly(&allocator,
        1.111f, value->outputs.main, audioSettings->blockSize);

    // The lastSample member should have been updated.
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(FLOAT_EPSILON,
        1.111f, value->lastSample,
        "lastSample should have been updated.");

    // After multiple calls to generate(),
    // the output should continue to contain the value parameter.
    value->signal.generate(value);
    value->signal.generate(value);
    testAssertBufferContainsValueOnly(&allocator,
        1.111f, value->outputs.main, audioSettings->blockSize);

    sig_dsp_Value_destroy(&allocator, value);
}

void test_sig_dsp_ConstantValue(void) {
    struct sig_dsp_ConstantValue* constVal = sig_dsp_ConstantValue_new(
        &allocator, context, 42.0f, NULL);

    // Output should contain the value, even prior to being evaluated.
    testAssertBufferContainsValueOnly(&allocator, 42.0f,
        constVal->outputs.main, audioSettings->blockSize);

    // The output should not change.
    constVal->signal.generate(constVal);
    testAssertBufferContainsValueOnly(&allocator, 42.0f,
        constVal->outputs.main, audioSettings->blockSize);
}

void test_sig_dsp_TimedTriggerCounter(void) {
    float halfBlockSecs = (audioSettings->blockSize / 2) /
        audioSettings->sampleRate;

    // A trigger right at the beginning of the input buffer.
    float* source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.0f, NULL);
    source[0] = 1.0;

    struct sig_dsp_TimedTriggerCounter* counter =
        sig_dsp_TimedTriggerCounter_new(&allocator, context, NULL);
    counter->inputs.source = source;
    counter->inputs.duration = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, halfBlockSecs, NULL);
    counter->inputs.count = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1.0f, NULL);

    // The output should contain a single trigger half block size.
    // (i.e. 24 samples after we received the
    // rising edge of the input trigger)
    counter->signal.generate(counter);
    float* expected = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.0f, NULL);
    expected[23] = 1.0f;
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, counter->outputs.main,
        audioSettings->blockSize);

    // The first trigger can happen later after the
    // "duration" has elapsed and it will be recognized
    // because it shouldn't start counting until a trigger is
    // received.
    source[0] = 0.0f;
    source[24] = 1.0f;
    counter->signal.generate(counter);
    sig_fillWithSilence(expected, audioSettings->blockSize);
    expected[47] = 1.0f;
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, counter->outputs.main,
        audioSettings->blockSize);

    // When the input contains two triggers in the
    // specified duration, but we're looking for one,
    // no trigger should be output.
    sig_fillWithSilence(source, audioSettings->blockSize);
    source[1] = 1.0f;
    source[20] = 1.0f;
    counter->signal.generate(counter);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(
        context->silence->outputs.main,
        counter->outputs.main,
        audioSettings->blockSize);

    // When we're looking for two triggers and we get two triggers,
    // one trigger should be fired.
    sig_fillWithValue(counter->inputs.count, audioSettings->blockSize,
        2.0f);
    counter->signal.generate(counter);
    sig_fillWithSilence(expected, audioSettings->blockSize);
    expected[24] = 1.0f;
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, counter->outputs.main,
        audioSettings->blockSize);

    // When we're looking for two triggers and
    // the second one comes too late,
    // No triggers should be fired.
    sig_fillWithSilence(source, audioSettings->blockSize);
    source[0] = 1.0f;
    source[25] = 1.0f;
    counter->signal.generate(counter);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(
        context->silence->outputs.main,
        counter->outputs.main,
        audioSettings->blockSize);
}

void test_sig_dsp_Mul(void) {
    struct sig_dsp_BinaryOp* gain = sig_dsp_Mul_new(&allocator, context, NULL);
    gain->inputs.left = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        0.5f, NULL);
    gain->inputs.right = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        440.0f, NULL);

    gain->signal.generate(gain);
    testAssertBufferContainsValueOnly(&allocator,
        220.0f, gain->outputs.main, audioSettings->blockSize);

    sig_fillWithValue(gain->inputs.left, audioSettings->blockSize, 0.0f);
    gain->signal.generate(gain);
    testAssertBufferContainsValueOnly(&allocator,
        0.0f, gain->outputs.main, audioSettings->blockSize);

    sig_fillWithValue(gain->inputs.left, audioSettings->blockSize, 2.0f);
    gain->signal.generate(gain);
    testAssertBufferContainsValueOnly(&allocator,
        880.0f, gain->outputs.main, audioSettings->blockSize);

    sig_fillWithValue(gain->inputs.left, audioSettings->blockSize, -1.0f);
    gain->signal.generate(gain);
    testAssertBufferContainsValueOnly(&allocator,
        -440.0f, gain->outputs.main, audioSettings->blockSize);

    sig_AudioBlock_destroy(&allocator, gain->inputs.left);
    sig_AudioBlock_destroy(&allocator, gain->inputs.right);
    sig_dsp_Mul_destroy(&allocator, gain);
}

void createOscInputs(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator* osc,
    float freq, float phaseOffset, float mul, float add) {

    osc->inputs.frequency = sig_AudioBlock_newWithValue(allocator,
        osc->signal.audioSettings, freq, NULL);
    osc->inputs.phaseOffset = sig_AudioBlock_newWithValue(allocator,
        osc->signal.audioSettings, phaseOffset, NULL);
    osc->inputs.mul = sig_AudioBlock_newWithValue(allocator,
        osc->signal.audioSettings, mul, NULL);
    osc->inputs.add = sig_AudioBlock_newWithValue(allocator,
        osc->signal.audioSettings, add, NULL);
}

void destroyOscInputs(struct sig_Allocator* allocator,
    struct sig_dsp_Oscillator_Inputs* sineInputs) {
    allocator->impl->free(allocator, sineInputs->frequency);
    allocator->impl->free(allocator, sineInputs->phaseOffset);
    allocator->impl->free(allocator, sineInputs->mul);
    allocator->impl->free(allocator, sineInputs->add);
}

void test_sig_dsp_SineOscillator(void) {
    // Generated from this program:
    /*
        #include <stddef.h>
        #include <math.h>
        #include <stdio.h>

        const float PI = 3.14159265358979323846f;
        const float TWOPI = 2.0f * PI;

        int main(int argc, char *argv[]) {
            float sr = 44100.0f;
            float freq = 440.0f;
            float phaseStep = freq / sr * TWOPI;
            float phase = 0.0f;
            for (size_t i = 0; i < 64; i++) {
                float sample = sinf(phase);
                phase = phase + phaseStep;
                printf("%.8ff, ", sample);
            }
        }
    */
    float expected[BLOCK_SIZE] = {
        0.00000000f, 0.06264833f, 0.12505053f, 0.18696144f,
        0.24813786f, 0.30833939f, 0.36732957f, 0.42487663f,
        0.48075449f, 0.53474361f, 0.58663195f, 0.63621557f,
        0.68329972f, 0.72769940f, 0.76924020f, 0.80775887f,
        0.84310418f, 0.87513721f, 0.90373212f, 0.92877656f,
        0.95017213f, 0.96783477f, 0.98169512f, 0.99169868f,
        0.99780619f, 0.99999368f, 0.99825245f, 0.99258947f,
        0.98302686f, 0.96960229f, 0.95236850f, 0.93139309f,
        0.90675867f, 0.87856185f, 0.84691346f, 0.81193781f,
        0.77377236f, 0.73256701f, 0.68848366f, 0.64169550f,
        0.59238636f, 0.54074991f, 0.48698899f, 0.43131489f,
        0.37394631f, 0.31510863f, 0.25503296f, 0.19395538f,
        0.13211580f, 0.06975718f, 0.00712451f, -0.05553614f,
        -0.11797862f, -0.17995760f, -0.24122958f, -0.30155385f,
        -0.36069342f, -0.41841593f, -0.47449467f, -0.52870923f,
        -0.58084673f, -0.63070220f, -0.67807990f, -0.72279370f
    };
    struct sig_SignalContext* mono441kContext = sig_SignalContext_new(
        &allocator, &mono441kAudioSettings, NULL);

    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        mono441kContext, NULL);
    createOscInputs(&allocator, sine, 440.0f, 0.0f, 1.0f, 0.0f);

    sine->signal.generate(sine);
    for (size_t i = 0; i < BLOCK_SIZE; i++) {
        TEST_ASSERT_FLOAT_WITHIN(0.00001,
            FLOAT_ARRAY(sine->outputs.main)[i],
            FLOAT_ARRAY(expected)[i]);
    }

    destroyOscInputs(&allocator, &sine->inputs);
    sig_dsp_SineOscillator_destroy(&allocator, sine);
    sig_SignalContext_destroy(&allocator, mono441kContext);
}

void test_test_sig_dsp_SineOscillator_isOffset(void) {
    float expected[BLOCK_SIZE] = {
        1.00000000f, 1.06264830f, 1.12505054f, 1.18696141f,
        1.24813783f, 1.30833936f, 1.36732960f, 1.42487669f,
        1.48075449f, 1.53474355f, 1.58663201f, 1.63621557f,
        1.68329978f, 1.72769940f, 1.76924014f, 1.80775881f,
        1.84310412f, 1.87513721f, 1.90373206f, 1.92877650f,
        1.95017219f, 1.96783471f, 1.98169518f, 1.99169874f,
        1.99780619f, 1.99999368f, 1.99825239f, 1.99258947f,
        1.98302686f, 1.96960235f, 1.95236850f, 1.93139315f,
        1.90675867f, 1.87856185f, 1.84691346f, 1.81193781f,
        1.77377236f, 1.73256707f, 1.68848372f, 1.64169550f,
        1.59238636f, 1.54074991f, 1.48698902f, 1.43131495f,
        1.37394631f, 1.31510866f, 1.25503302f, 1.19395542f,
        1.13211584f, 1.06975722f, 1.00712454f, 0.94446385f,
        0.88202137f, 0.82004237f, 0.75877041f, 0.69844615f,
        0.63930655f, 0.58158410f, 0.52550530f, 0.47129077f,
        0.41915327f, 0.36929780f, 0.32192010f, 0.27720630f
    };

    struct sig_SignalContext* mono441kContext = sig_SignalContext_new(
        &allocator, &mono441kAudioSettings, NULL);

    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        mono441kContext, NULL);
    createOscInputs(&allocator, sine, 440.0f, 0.0f, 1.0f, 1.0f);

    sine->signal.generate(sine);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(
        expected,
        sine->outputs.main,
        sine->signal.audioSettings->blockSize);

    destroyOscInputs(&allocator, &sine->inputs);
    sig_dsp_SineOscillator_destroy(&allocator, sine);
    sig_SignalContext_destroy(&allocator, mono441kContext);
}

void test_sig_dsp_SineOscillator_accumulatesPhase(void) {
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    createOscInputs(&allocator, sine, 440.0f, 0.0f, 1.0f, 0.0f);

    // 440 Hz frequency at 48 KHz sample rate.
    float phaseStep = 0.00916667f;

    sine->signal.generate(sine);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(
        0.000001,
        phaseStep * 48.0,
        sig_osc_Oscillator_normalizedPhase(sine->state.phaseAccumulator),
        "The phase accumulator should have been incremented for each sample in the block."
    );

    sine->signal.generate(sine);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(
        0.000001,
        phaseStep * 96.0,
        sig_osc_Oscillator_normalizedPhase(sine->state.phaseAccumulator),
        "The phase accumulator should have continued to be incremented when generating a second block."
    );

    destroyOscInputs(&allocator, &sine->inputs);
    sig_dsp_SineOscillator_destroy(&allocator, sine);
}

void test_sig_dsp_SineOscillator_phaseWrapsAt2PI(void) {
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    createOscInputs(&allocator, sine, 440.0f, 0.0f, 1.0f, 0.0f);

    sine->signal.generate(sine);
    sine->signal.generate(sine);
    sine->signal.generate(sine);

    // Three blocks of 48 samples at 440 Hz and 48 kHz are 1.32 cycles.
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(
        0.000001,
        0.32,
        sig_osc_Oscillator_normalizedPhase(sine->state.phaseAccumulator),
        "The phase accumulator should wrap around when it is greater than 1.0 (i.e. a normalized equivalent to 2*PI)."
    );

    destroyOscInputs(&allocator, &sine->inputs);
    sig_dsp_SineOscillator_destroy(&allocator, sine);
}

void testDust(struct sig_dsp_Dust* dust,
    float min, float max, int16_t expectedNumDustPerBlock) {
    dust->signal.generate(dust);

    testAssertBufferNotSilent(&allocator, dust->outputs.main,
        audioSettings->blockSize);
    testAssertBufferValuesInRange(dust->outputs.main,
        audioSettings->blockSize, min, max);
    // Signal should generate a number of non-zero samples
    // within 0.5% of the expected number (since it's random).
    testAssertGeneratedSignalContainsApproxNumNonZeroSamples(
        &dust->signal, dust->outputs.main, expectedNumDustPerBlock,
        0.005, 1500);
}

void test_sig_dsp_Dust(void) {
    int32_t expectedNumDustPerBlock = 5;
    float density = (audioSettings->sampleRate /
        audioSettings->blockSize) * expectedNumDustPerBlock;

    struct sig_dsp_Dust* dust = sig_dsp_Dust_new(&allocator, context, NULL);
    dust->inputs.density = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, density, NULL);

    // Unipolar output.
    testDust(dust, 0.0f, 1.0f, expectedNumDustPerBlock);

    // Bipolar output.
    dust->parameters.bipolar = 1.0f;
    testDust(dust, -1.0f, 1.0f, expectedNumDustPerBlock);

    allocator.impl->free(&allocator, dust->inputs.density);
    sig_dsp_Dust_destroy(&allocator, dust);
}

void test_sig_dsp_Dust_new_generatesOneImpulsePerSecond(void) {
    struct sig_dsp_Dust* dust = sig_dsp_Dust_new(&allocator, context, NULL);
    const float duration = 100.0f;
    const size_t numBlocks = (size_t) (duration * audioSettings->sampleRate /
        audioSettings->blockSize);

    sig_randf_seed(1);
    size_t numImpulses = 0;
    for (size_t block = 0; block < numBlocks; block++) {
        dust->signal.generate(dust);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            numImpulses += FLOAT_ARRAY(dust->outputs.main)[i] > 0.0f;
        }
    }

    // The impulses are random, so their number is only close to 100.
    TEST_ASSERT_INT_WITHIN(30, 100, numImpulses);
}

void test_sig_dsp_Dust_becomesSilentAtZeroDensity(void) {
    struct sig_dsp_Dust* dust = sig_dsp_Dust_new(&allocator, context, NULL);
    dust->inputs.density = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, audioSettings->sampleRate, NULL);
    dust->signal.generate(dust);
    testAssertBufferNotSilent(&allocator, dust->outputs.main,
        audioSettings->blockSize);

    dust->inputs.density = context->silence->outputs.main;
    dust->signal.generate(dust);
    testAssertBufferIsSilent(&allocator, dust->outputs.main,
        audioSettings->blockSize);
}

void generateAndAssertDustRange(struct sig_dsp_Dust* dust, float expectedMin,
    float expectedMax) {
    float min = 0.0f;
    float max = 0.0f;
    for (size_t block = 0; block < 100; block++) {
        dust->signal.generate(dust);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            min = sig_fminf(min, FLOAT_ARRAY(dust->outputs.main)[i]);
            max = sig_fmaxf(max, FLOAT_ARRAY(dust->outputs.main)[i]);
        }
    }

    TEST_ASSERT_FLOAT_WITHIN(0.01f, expectedMin, min);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, expectedMax, max);
}

void test_sig_dsp_Dust_changesToBipolar(void) {
    struct sig_dsp_Dust* dust = sig_dsp_Dust_new(&allocator, context, NULL);
    dust->inputs.density = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, audioSettings->sampleRate * 0.5f, NULL);
    sig_randf_seed(1);
    generateAndAssertDustRange(dust, 0.0f, 1.0f);

    dust->parameters.bipolar = 1.0f;

    generateAndAssertDustRange(dust, -1.0f, 1.0f);
}

void test_sig_dsp_Dust_changesToUnipolar(void) {
    struct sig_dsp_Dust* dust = sig_dsp_Dust_new(&allocator, context, NULL);
    dust->inputs.density = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, audioSettings->sampleRate * 0.5f, NULL);
    dust->parameters.bipolar = 1.0f;
    sig_randf_seed(1);
    generateAndAssertDustRange(dust, -1.0f, 1.0f);

    dust->parameters.bipolar = 0.0f;

    generateAndAssertDustRange(dust, 0.0f, 1.0f);
}


struct sig_test_BufferPlayer* WaveformPlayer_new(
    sig_waveform_generator waveform,
    float sampleRate, float freq, float duration) {
    struct sig_Buffer* waveformBuffer = sig_Buffer_new(&allocator,
        (size_t) (audioSettings->sampleRate * duration), NULL);

    sig_Buffer_fillWithWaveform(waveformBuffer, waveform,
        sampleRate, 0.0f, freq);

    return sig_test_BufferPlayer_new(&allocator, context,
        waveformBuffer);
}

void WaveformPlayer_destroy(struct sig_test_BufferPlayer* player) {
    sig_Buffer_destroy(&allocator, player->buffer);
    sig_test_BufferPlayer_destroy(&allocator, player);
}

void testClockDetector(struct sig_test_BufferPlayer* clockPlayer,
    float duration, float expectedFreq) {
    struct sig_dsp_ClockDetector* det = sig_dsp_ClockDetector_new(
        &allocator, context, NULL);
    det->inputs.source = clockPlayer->outputs.main;

    struct sig_Signal* signals[2] = {&clockPlayer->signal, &det->signal};
    evaluateSignals(audioSettings, signals, 2, duration);

    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.0002,
        expectedFreq,
        FLOAT_ARRAY(det->outputs.main)[0],
        "The clock's frequency should have been detected correctly.");

    float expectedBPM = expectedFreq * 60.0f;

    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.05,
        expectedBPM,
        FLOAT_ARRAY(det->outputs.bpm)[0],
        "The clock's bpm tempo should have been detected correctly.");

    sig_dsp_ClockDetector_destroy(&allocator, det);
}

void testClockDetector_SingleWaveform(sig_waveform_generator waveform,
    float bufferDuration, float clockFreq) {
    struct sig_test_BufferPlayer* clockPlayer =
        WaveformPlayer_new(waveform, audioSettings->sampleRate,
            clockFreq, bufferDuration);

    testClockDetector(clockPlayer, bufferDuration, clockFreq);

    WaveformPlayer_destroy(clockPlayer);
}

void test_sig_dsp_ClockDetector_square(void) {
    // Square wave, 2Hz for two seconds.
    testClockDetector_SingleWaveform(sig_waveform_square, 2.0f, 2.0f);
}

void test_sig_dsp_ClockDetector_sine(void) {
    // Sine wave, 10 Hz.
    testClockDetector_SingleWaveform(sig_waveform_sine, 2.0f, 10.0f);
}

void test_sig_dsp_ClockDetector_slowDown(void) {
    float bufferDuration = 2.0f;
    size_t bufferLen = (size_t) (audioSettings->sampleRate * bufferDuration);
    size_t halfBufferLen = bufferLen / 2;
    float fastSpeed = 10.0f;
    float slowSpeed = 2.0f;

    struct sig_Buffer* waveformBuffer = sig_Buffer_new(&allocator, bufferLen,
        NULL);

    struct sig_Buffer* fastSection = sig_BufferView_new(&allocator,
        waveformBuffer, 0, halfBufferLen, NULL);
    sig_Buffer_fillWithWaveform(fastSection, sig_waveform_square,
        audioSettings->sampleRate, 0.0f, fastSpeed);

    struct sig_Buffer* slowSection = sig_BufferView_new(&allocator,
        waveformBuffer, halfBufferLen, halfBufferLen, NULL);
    sig_Buffer_fillWithWaveform(slowSection, sig_waveform_square,
        audioSettings->sampleRate, 0.0f, slowSpeed);

    struct sig_test_BufferPlayer* clockPlayer = sig_test_BufferPlayer_new(
        &allocator, context, waveformBuffer);

    testClockDetector(clockPlayer, bufferDuration, slowSpeed);

    sig_BufferView_destroy(&allocator, fastSection);
    sig_BufferView_destroy(&allocator, slowSection);
    sig_Buffer_destroy(&allocator, waveformBuffer);
    sig_test_BufferPlayer_destroy(&allocator, clockPlayer);
}

void test_sig_dsp_ClockDetector_stop(void) {
    float bufferDuration = 122.0f;
    float clockDuration = 1.0f;
    size_t bufferLen = (size_t) (audioSettings->sampleRate * bufferDuration);
    size_t clockSectionLen = (size_t)
        (audioSettings->sampleRate * clockDuration);
    size_t silentSectionLen = (size_t)
        (audioSettings->sampleRate * (bufferDuration - clockDuration));
    float clockFreq = 10.0f;

    struct sig_Buffer* waveformBuffer = sig_Buffer_new(&allocator, bufferLen,
        NULL);

    struct sig_Buffer* clockSection = sig_BufferView_new(&allocator,
        waveformBuffer, 0, clockSectionLen, NULL);
    sig_Buffer_fillWithWaveform(clockSection, sig_waveform_square,
        audioSettings->sampleRate, 0.0f, clockFreq);

    struct sig_Buffer* silentSection = sig_BufferView_new(&allocator,
        waveformBuffer, clockSectionLen, silentSectionLen, NULL);
    sig_Buffer_fillWithSilence(silentSection);

    struct sig_test_BufferPlayer* clockPlayer = sig_test_BufferPlayer_new(
        &allocator, context, waveformBuffer);

    // When it no longer receives clock pulses, the detector
    // should hold on to whatever tempo it last calculated.
    testClockDetector(clockPlayer, bufferDuration, clockFreq);

    sig_BufferView_destroy(&allocator, silentSection);
    sig_BufferView_destroy(&allocator, clockSection);
    sig_test_BufferPlayer_destroy(&allocator, clockPlayer);
    sig_Buffer_destroy(&allocator, waveformBuffer);
}

void runTimedGate(struct sig_test_BufferPlayer* triggerPlayer,
    struct sig_Buffer* recBuffer, float recDuration, float gateDuration,
    float resetOnTrigger, float bipolar) {
    struct sig_dsp_TimedGate* timedGate = sig_dsp_TimedGate_new(&allocator,
        context, NULL);
    timedGate->inputs.duration = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, gateDuration, NULL);
    timedGate->inputs.trigger = triggerPlayer->outputs.main;

    timedGate->parameters.resetOnTrigger = resetOnTrigger;
    timedGate->parameters.bipolar = bipolar;

    struct sig_test_BufferRecorder* recorder = sig_test_BufferRecorder_new(
        &allocator, context, recBuffer);
    recorder->inputs.source = timedGate->outputs.main;

    struct sig_Signal* signals[3] = {
        &triggerPlayer->signal, &timedGate->signal, &recorder->signal};

    evaluateSignals(audioSettings, signals, 3, recDuration);
}


void test_sig_dsp_TimedGate_unipolar(void) {
    float recDuration = 1.0f;
    float recDurationSamples = sig_secondsToSamples(audioSettings,
        recDuration);
    float gateDuration = 0.1f;
    float gateDurationSamples = sig_secondsToSamples(audioSettings,
        gateDuration);

    // One trigger, after 10 samples have elapsed.
    struct sig_Buffer* triggerBuffer = sig_Buffer_new(&allocator,
        recDurationSamples, NULL);
    sig_Buffer_fillWithSilence(triggerBuffer);
    FLOAT_ARRAY(triggerBuffer->samples)[10] = 1.0f;
    struct sig_test_BufferPlayer* triggerPlayer = sig_test_BufferPlayer_new(
        &allocator, context, triggerBuffer);

    struct sig_Buffer* recBuffer = sig_Buffer_new(&allocator,
        recDurationSamples, NULL);

    runTimedGate(triggerPlayer, recBuffer, recDuration, gateDuration,
        0.0f, 0.0f);

    // First 9 samples, prior to the trigger, should be silent.
    struct sig_Buffer* startSection = sig_BufferView_new(&allocator,
        recBuffer, 0, 10, NULL);
    testAssertBufferIsSilent(&allocator,
        startSection->samples, startSection->length);

    // Gate should be high for the specified duration.
    struct sig_Buffer* gateSection = sig_BufferView_new(&allocator,
        recBuffer, 10, gateDurationSamples, NULL);
    testAssertBufferContainsValueOnly(&allocator, 1.0,
        gateSection->samples, gateSection->length);

    // All samples after the gate should be silent.
    size_t endSectionIdx = 10 + gateDurationSamples;
    struct sig_Buffer* endSection = sig_BufferView_new(&allocator,
        recBuffer, endSectionIdx, recBuffer->length - endSectionIdx, NULL);
    testAssertBufferIsSilent(&allocator, endSection->samples,
        endSection->length);
}

void test_sig_dsp_TimedGate_resetOnTrigger(void) {
    float recDuration = 0.3f;
    size_t recDurationSamples = sig_secondsToSamples(audioSettings,
        recDuration);
    float gateDuration = 0.1f;
    size_t gateDurationSamples = sig_secondsToSamples(audioSettings,
        gateDuration);
    size_t triggerIndices[2] = {0, (size_t) gateDurationSamples / 2};

    struct sig_Buffer* triggerBuffer = sig_Buffer_new(&allocator,
        recDurationSamples, NULL);
    sig_Buffer_fillWithSilence(triggerBuffer);
    FLOAT_ARRAY(triggerBuffer->samples)[triggerIndices[0]] = 1.0f;
    FLOAT_ARRAY(triggerBuffer->samples)[triggerIndices[1]] = 1.0f;

    struct sig_test_BufferPlayer* triggerPlayer = sig_test_BufferPlayer_new(
        &allocator, context, triggerBuffer);

    struct sig_Buffer* recBuffer = sig_Buffer_new(&allocator,
        recDurationSamples, NULL);

    runTimedGate(triggerPlayer, recBuffer, recDuration, gateDuration,
        1.0f, 0.0f);

    // The gate should open right away.
    // Halfway through the first gate, the signal should drop for one sample
    // and then reopen, staying high for gateDurationSamples.
    struct sig_Buffer* firstGate = sig_BufferView_new(&allocator,
        recBuffer, 0, triggerIndices[1], NULL);

    testAssertBufferContainsValueOnly(&allocator, 1.0,
        firstGate->samples, firstGate->length);

    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(0.0f,
        FLOAT_ARRAY(recBuffer->samples)[triggerIndices[1]],
        "When the second trigger fires, the gate should drop to zero for one sample.");

    // The second gate should be high for the full gate duration.
    size_t secondGateStartIdx = triggerIndices[1] + 1;
    size_t secondGateLen = gateDurationSamples;
    struct sig_Buffer* secondGate = sig_BufferView_new(&allocator,
        recBuffer, secondGateStartIdx, secondGateLen, NULL);
    testAssertBufferContainsValueOnly(&allocator, 1.0,
        secondGate->samples, secondGate->length);

    // Afterwards we should have only silence.
    size_t silenceStartIdx = secondGateStartIdx + secondGateLen;
    size_t silenceLength = recBuffer->length - silenceStartIdx;
    struct sig_Buffer* silence = sig_BufferView_new(&allocator,
        recBuffer, silenceStartIdx, silenceLength, NULL);
    testAssertBufferIsSilent(&allocator, silence->samples, silence->length);
}

void test_sig_dsp_TimedGate_bipolar(void) {
    float recDuration = 0.3f;
    size_t recDurationSamples = sig_secondsToSamples(audioSettings,
        recDuration);
    float gateDuration = 0.1f;
    size_t gateDurationSamples = sig_secondsToSamples(audioSettings,
        gateDuration);

    struct sig_Buffer* triggerBuffer = sig_Buffer_new(&allocator,
        recDurationSamples, NULL);
    sig_Buffer_fillWithSilence(triggerBuffer);
    FLOAT_ARRAY(triggerBuffer->samples)[0] = 0.5f;
    FLOAT_ARRAY(triggerBuffer->samples)[gateDurationSamples] = -0.5f;
    FLOAT_ARRAY(triggerBuffer->samples)[gateDurationSamples * 2] = 0.75f;

    struct sig_test_BufferPlayer* triggerPlayer = sig_test_BufferPlayer_new(
        &allocator, context, triggerBuffer);

    struct sig_Buffer* recBuffer = sig_Buffer_new(&allocator,
        recDurationSamples, NULL);

    runTimedGate(triggerPlayer, recBuffer, recDuration, gateDuration,
        0.0f, 1.0f);

    // The gate should open right away and be positive,
    // and match the amplitude of the trigger.
    struct sig_Buffer* firstGate = sig_BufferView_new(&allocator,
        recBuffer, 0, gateDurationSamples, NULL);
    testAssertBufferContainsValueOnly(&allocator, 0.5f,
        firstGate->samples, firstGate->length);

    // The second gate should be negative and also match the amplitude
    // of the trigger.
    size_t secondGateStartIdx = gateDurationSamples;
    size_t secondGateLen = gateDurationSamples;
    struct sig_Buffer* secondGate = sig_BufferView_new(&allocator,
        recBuffer, secondGateStartIdx, secondGateLen, NULL);
    testAssertBufferContainsValueOnly(&allocator, -0.5f,
        secondGate->samples, secondGate->length);

    // The third gate should also match the gate value.
    size_t thirdGateStartIdx = gateDurationSamples * 2;
    size_t thirdGateLen = gateDurationSamples;
    struct sig_Buffer* thirdGate = sig_BufferView_new(&allocator,
        recBuffer, thirdGateStartIdx, thirdGateLen, NULL);
    testAssertBufferContainsValueOnly(&allocator, 0.75f,
        thirdGate->samples, thirdGate->length);
}

struct sig_dsp_TimedGate* newTimedGateWithDuration(float duration) {
    struct sig_dsp_TimedGate* gate = sig_dsp_TimedGate_new(&allocator,
        context, NULL);
    gate->inputs.trigger = sig_AudioBlock_newSilent(&allocator, audioSettings,
        NULL);
    gate->inputs.duration = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, duration / audioSettings->sampleRate, NULL);

    return gate;
}

void test_sig_dsp_TimedGate_unipolarIgnoresNegativeTriggers(void) {
    struct sig_dsp_TimedGate* gate = newTimedGateWithDuration(8.0f);
    FLOAT_ARRAY(gate->inputs.trigger)[4] = -0.5f;

    gate->signal.generate(gate);

    testAssertBufferIsSilent(&allocator, gate->outputs.main,
        audioSettings->blockSize);
}

void test_sig_dsp_TimedGate_extendsOpenGateWithoutReset(void) {
    struct sig_dsp_TimedGate* gate = newTimedGateWithDuration(8.0f);
    FLOAT_ARRAY(gate->inputs.trigger)[0] = 0.5f;
    FLOAT_ARRAY(gate->inputs.trigger)[4] = 0.75f;

    gate->signal.generate(gate);

    const float expected[16] = {
        0.5f, 0.5f, 0.5f, 0.5f,
        0.75f, 0.75f, 0.75f, 0.75f, 0.75f, 0.75f, 0.75f, 0.75f,
        0.0f, 0.0f, 0.0f, 0.0f
    };
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(gate->outputs.main),
        16);
}

void test_sig_dsp_TimedGate_readsDurationAtEachTrigger(void) {
    struct sig_dsp_TimedGate* gate = newTimedGateWithDuration(2.0f);
    FLOAT_ARRAY(gate->inputs.trigger)[0] = 1.0f;
    FLOAT_ARRAY(gate->inputs.trigger)[8] = 1.0f;
    FLOAT_ARRAY(gate->inputs.duration)[8] = 4.0f / audioSettings->sampleRate;

    gate->signal.generate(gate);

    const float expected[16] = {
        1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f
    };
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(gate->outputs.main),
        16);
}

void test_sig_dsp_DustGate_destroy_keepsSharedUnity(void) {
    struct sig_dsp_DustGate* dustGate = sig_dsp_DustGate_new(&allocator,
        context, NULL);
    sig_dsp_DustGate_destroy(&allocator, dustGate);

    // If the destructor freed the context's unity block,
    // one of these allocations will reuse its memory.
    const size_t numBlocks = 16;
    for (size_t i = 0; i < numBlocks; i++) {
        sig_AudioBlock_newWithValue(&allocator, audioSettings, 42.0f, NULL);
    }

    testAssertBufferContainsValueOnly(&allocator, 1.0f,
        context->unity->outputs.main, audioSettings->blockSize);
}

void test_sig_dsp_DustGate_new_isUnipolar(void) {
    // Construct a DustGate from memory that contains
    // a destroyed DustGate's bipolar setting.
    struct sig_dsp_DustGate* destroyed = sig_dsp_DustGate_new(&allocator,
        context, NULL);
    destroyed->parameters.bipolar = 1.0f;
    sig_dsp_DustGate_destroy(&allocator, destroyed);
    struct sig_dsp_DustGate* dustGate = sig_dsp_DustGate_new(&allocator,
        context, NULL);

    float_array_ptr density = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, audioSettings->sampleRate * 0.5f, NULL);
    float_array_ptr durationPercentage = sig_AudioBlock_newWithValue(
        &allocator, audioSettings, 0.5f, NULL);
    dustGate->inputs.density = density;
    dustGate->inputs.durationPercentage = durationPercentage;

    sig_randf_seed(1);
    dustGate->signal.generate(dustGate);

    testAssertBufferNotSilent(&allocator, dustGate->outputs.main,
        audioSettings->blockSize);
    testAssertBufferValuesInRange(dustGate->outputs.main,
        audioSettings->blockSize, 0.0f, 1.0f);

    sig_dsp_DustGate_destroy(&allocator, dustGate);
    sig_AudioBlock_destroy(&allocator, durationPercentage);
    sig_AudioBlock_destroy(&allocator, density);
}

void generateAndAssertFirstGateLength(size_t expected,
    struct sig_dsp_DustGate* dustGate) {
    size_t gateLength = 0;
    bool hasClosed = false;

    for (size_t block = 0; block < 100 && !hasClosed; block++) {
        dustGate->signal.generate(dustGate);
        for (size_t i = 0; i < audioSettings->blockSize && !hasClosed; i++) {
            bool isOpen = FLOAT_ARRAY(dustGate->outputs.main)[i] != 0.0f;
            hasClosed = gateLength > 0 && !isOpen;
            gateLength += isOpen ? 1 : 0;
        }
    }

    TEST_ASSERT_EQUAL_size_t(expected, gateLength);
}

void test_sig_dsp_DustGate_gateLengthIsPercentageOfMeanInterval(void) {
    struct sig_dsp_DustGate* dustGate = sig_dsp_DustGate_new(&allocator,
        context, NULL);
    dustGate->inputs.density = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 100.0f, NULL);

    // At 100 pulses per second, there are 480 samples between pulses on
    // average.
    dustGate->inputs.durationPercentage = sig_AudioBlock_newWithValue(
        &allocator, audioSettings, 0.1f, NULL);
    sig_randf_seed(2);
    generateAndAssertFirstGateLength(48, dustGate);
}

void generateAndTestListIndex(struct sig_dsp_Value* idx, float idxValue,
    struct sig_dsp_List* list, float expectedListValue) {
    idx->parameters.value = idxValue;
    idx->signal.generate(idx);
    list->signal.generate(list);
    testAssertBufferContainsValueOnly(&allocator, expectedListValue,
        list->outputs.main, audioSettings->blockSize);
}

void test_sig_dsp_List_wrapping(void) {
    struct sig_dsp_Value* idx = sig_dsp_Value_new(&allocator,
        context, NULL);

    float listItems[5] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    struct sig_Buffer listBuffer = {
        .length = 5,
        .samples = listItems
    };

    struct sig_dsp_List* list = sig_dsp_List_new(&allocator, context, NULL);
    list->list = &listBuffer;
    list->inputs.index = idx->outputs.main;

    // No index rounding required.
    generateAndTestListIndex(idx, 0.0f, list, 1.0f);
    testAssertBufferContainsValueOnly(&allocator, 5.0f,
        list->outputs.length, audioSettings->blockSize);

    // Index is normalized between 0.0->1.0f,
    // so there are values at 0.0, 0.25 0.5 0.75, 1.0
    // Fractional indexes less than halfway should be rounded down.
    generateAndTestListIndex(idx, 0.12f, list, 1.0f);

    // Fractional indexes >= half should be rounded up.
    generateAndTestListIndex(idx, 0.125f, list, 2.0f);

    // Fractional indexes >= half should be rounded up.
    generateAndTestListIndex(idx, 0.25f, list, 2.0f);

    // Another even index.
    generateAndTestListIndex(idx, 0.5f, list, 3.0f);

    // Nearly the last index.
    generateAndTestListIndex(idx, 0.99f, list, 5.0f);

    // Just past the first index.
    generateAndTestListIndex(idx, 0.00001f, list, 1.0f);

    // Exactly the last index.
    generateAndTestListIndex(idx, 1.0f, list, 5.0f);

    // A slightly out of bounds index should round down to the last index.
    generateAndTestListIndex(idx, 1.1f, list, 5.0f);

    // But a larger index should wrap and round up.
    generateAndTestListIndex(idx, 1.25f, list, 2.0f);

    // Larger indices should wrap around past the beginning.
    generateAndTestListIndex(idx, 1.5f, list, 3.0f);

    // Very large indices should wrap around several times.
    generateAndTestListIndex(idx, 3.0f, list, 5.0f);

    // Negative indices should wrap around the end.
    // Note the index "shift" here: -0.25 should point
    // to the last value in the list.
    generateAndTestListIndex(idx, -0.25f, list, 5.0f);

    // But not if they're not negative enough.
    generateAndTestListIndex(idx, -0.12f, list, 1.0f);

    // Very negative indices should keep wrapping around.
    generateAndTestListIndex(idx, -1.5f, list, 5.0f);

    // Small lists should work.
    float small[2] = {1.0f, 2.0f};
    listBuffer.length = 2;
    listBuffer.samples = small;
    generateAndTestListIndex(idx, 0.0f, list, 1.0f);
    generateAndTestListIndex(idx, 1.0f, list, 2.0f);
    generateAndTestListIndex(idx, 0.5f, list, 2.0f);
    generateAndTestListIndex(idx, 0.25f, list, 1.0f);
    generateAndTestListIndex(idx, -1.0f, list, 2.0f);
    generateAndTestListIndex(idx, -0.25f, list, 1.0f);
    generateAndTestListIndex(idx, -0.5f, list, 2.0f);

    // Very small lists should work.
    float verySmall[1] = {1.0f};
    listBuffer.length = 1;
    listBuffer.samples = verySmall;
    generateAndTestListIndex(idx, 1.0f, list, 1.0f);
    generateAndTestListIndex(idx, 0.0f, list, 1.0f);
    generateAndTestListIndex(idx, 0.5f, list, 1.0f);
    generateAndTestListIndex(idx, -0.5f, list, 1.0f);
    generateAndTestListIndex(idx, -1.15f, list, 1.0f);
}

void test_sig_dsp_List_noNormalization(void) {
    struct sig_dsp_Value* idx = sig_dsp_Value_new(&allocator,
        context, NULL);

    float listItems[5] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    struct sig_Buffer listBuffer = {
        .length = 5,
        .samples = listItems
    };

    struct sig_dsp_List* list = sig_dsp_List_new(&allocator, context, NULL);
    list->parameters.normalizeIndex = 0.0f;
    list->list = &listBuffer;
    list->inputs.index = idx->outputs.main;

    // No interpolation.

    // Exactly the first index.
    generateAndTestListIndex(idx, 0.0f, list, 1.0f);

    // Exactly the last index.
    generateAndTestListIndex(idx, 4.0f, list, 5.0f);

    // Wrap around.
    generateAndTestListIndex(idx, 5.0f, list, 2.0f);

    // Fractional index, round down.
    generateAndTestListIndex(idx, 5.1f, list, 2.0f);

    // Fractional index, round up.
    generateAndTestListIndex(idx, 1.8f, list, 3.0f);

    // Interpolation
    list->parameters.interpolate = 1.0f;
    generateAndTestListIndex(idx, 5.1f, list, 2.1f);

    // Wrap around, interpolation.
    generateAndTestListIndex(idx, -2.5f, list, 3.5f);
}

void test_sig_dsp_List_clamping(void) {
    struct sig_dsp_Value* idx = sig_dsp_Value_new(&allocator,
        context, NULL);

    float listItems[5] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    struct sig_Buffer listBuffer = {
        .length = 5,
        .samples = listItems
    };

    struct sig_dsp_List* list = sig_dsp_List_new(&allocator, context, NULL);
    list->parameters.wrap = 0.0f;
    list->list = &listBuffer;
    list->inputs.index = idx->outputs.main;

    generateAndTestListIndex(idx, 0.0f, list, 1.0f);
    generateAndTestListIndex(idx, 0.00001f, list, 1.0f);
    generateAndTestListIndex(idx, 0.99f, list, 5.0f);
    generateAndTestListIndex(idx, 1.0f, list, 5.0f);
    generateAndTestListIndex(idx, 1.001f, list, 5.0f);
    generateAndTestListIndex(idx, 1.125f, list, 5.0f);
    generateAndTestListIndex(idx, 1.25f, list, 5.0f);
    generateAndTestListIndex(idx, 3.0f, list, 5.0f);
    generateAndTestListIndex(idx, -0.00001f, list, 1.0f);
    generateAndTestListIndex(idx, -0.99f, list, 1.0f);
    generateAndTestListIndex(idx, -1.5f, list, 1.0f);
}

void test_sig_dsp_List_interpolation(void) {
    struct sig_dsp_Value* idx = sig_dsp_Value_new(&allocator,
        context, NULL);

    float listItems[5] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    struct sig_Buffer listBuffer = {
        .length = 5,
        .samples = listItems
    };

    struct sig_dsp_List* list = sig_dsp_List_new(&allocator, context, NULL);
    list->parameters.wrap = 1.0f;
    list->parameters.interpolate = 1.0f;
    list->parameters.normalizeIndex = 1.0f;
    list->list = &listBuffer;
    list->inputs.index = idx->outputs.main;

    // Start
    generateAndTestListIndex(idx, 0.0f, list, 1.0f);

    // Interpolated
    generateAndTestListIndex(idx, 0.1f, list, 1.4f);

    // Halfway
    generateAndTestListIndex(idx, 0.5f, list, 3.0f);

    // Interpolated
    generateAndTestListIndex(idx, 0.6f, list, 3.4f);

    // End
    generateAndTestListIndex(idx, 1.0f, list, 5.0f);

    // Almost end.
    generateAndTestListIndex(idx, 0.99999999999f, list, 5.0f);

    // Wrap around and interpolate. 1.1f should be the same as 0.1f
    generateAndTestListIndex(idx, 1.1f, list, 1.4f);
}

void test_sig_dsp_List_noList(void) {
    struct sig_dsp_Value* idx = sig_dsp_Value_new(&allocator,
        context, NULL);

    float empty[1] = {42.0f};  // Not so empty, because MSVC.
    struct sig_Buffer listBuffer = {
        .length = 0,
        .samples = empty
    };

    struct sig_dsp_List* list = sig_dsp_List_new(&allocator, context, NULL);
    list->inputs.index = idx->outputs.main;

    // A NULL list should return silence.
    list->signal.generate(list);
    testAssertBufferIsSilent(&allocator, list->outputs.main,
        audioSettings->blockSize);
    testAssertBufferIsSilent(&allocator, list->outputs.length,
        audioSettings->blockSize);

    // An empty list should return silence.
    list->list = &listBuffer;
    list->signal.generate(list);
    testAssertBufferIsSilent(&allocator, list->outputs.main,
        audioSettings->blockSize);
    testAssertBufferIsSilent(&allocator, list->outputs.length,
        audioSettings->blockSize);

}

void test_sig_dsp_DCBlock_AC(void) {
    struct sig_dsp_DCBlock* dcBlock = sig_dsp_DCBlock_new(&allocator,
        context, NULL);

    // Test a signal at > 5Hz. It should pass through unattenuated.
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(
        &allocator, context, NULL);
    sine->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f, NULL);
    dcBlock->inputs.source = sine->outputs.main;

    // Generate some sample blocks,
    // giving time for the filter to settle.
    for (size_t i = 0; i < 4000; i++) {
        sine->signal.generate(sine);
        dcBlock->signal.generate(dcBlock);
    }

    // The filter is probably not phase-preserving, so we can't
    // test for exact values, but we can at least check the basics.
    // TODO: Implement an FFT analysis of the output
    // to verify that the frequency content is as expected.
    testAssertBufferNotSilent(&allocator,dcBlock->outputs.main,
        context->audioSettings->blockSize);
    testAssertBufferValuesInRange(dcBlock->outputs.main,
        context->audioSettings->blockSize, -1.0f, 1.0f);
}

void test_sig_dsp_DCBlock_DC(void) {
    struct sig_dsp_DCBlock* dcBlock = sig_dsp_DCBlock_new(&allocator,
        context, NULL);

    // A steady DC signal—output should be nearly silent.
    dcBlock = sig_dsp_DCBlock_new(&allocator, context, NULL);
    struct sig_dsp_ConstantValue* constant = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    dcBlock->inputs.source = constant->outputs.main;

    for (size_t i = 0; i < 4000; i++) {
        dcBlock->signal.generate(dcBlock);
    }

    testAssertSamplesBelowDB(dcBlock->outputs.main,
        -180.0f, 1.0f, context->audioSettings->blockSize);
}

void test_sig_shape_softClip(void) {
    // Below the threshold the sample passes through unchanged.
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sig_shape_softClip(0.5f, 0.8f));
    TEST_ASSERT_EQUAL_FLOAT(-0.5f, sig_shape_softClip(-0.5f, 0.8f));
    TEST_ASSERT_EQUAL_FLOAT(0.8f, sig_shape_softClip(0.8f, 0.8f));

    // The response is odd symmetric.
    TEST_ASSERT_EQUAL_FLOAT(sig_shape_softClip(1.2f, 0.8f),
        -sig_shape_softClip(-1.2f, 0.8f));

    // Above the threshold the sample is compressed but keeps increasing.
    TEST_ASSERT_TRUE(sig_shape_softClip(1.0f, 0.8f) > 0.8f);
    TEST_ASSERT_TRUE(sig_shape_softClip(1.0f, 0.8f) < sig_shape_softClip(1.2f,
        0.8f));

    // Large samples approach full scale without exceeding it.
    TEST_ASSERT_TRUE(sig_shape_softClip(100.0f, 0.8f) > 0.99f);
    TEST_ASSERT_TRUE(sig_shape_softClip(100.0f, 0.8f) <= 1.0f);

    // The threshold is clamped to a usable range.
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sig_shape_softClip(0.5f, 1.5f));
}

void test_sig_dsp_SoftClip(void) {
    struct sig_dsp_SoftClip* softClip = sig_dsp_SoftClip_new(&allocator,
        context, NULL);
    softClip->parameters.threshold = 0.8f;

    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 2.0f, NULL);
    softClip->inputs.source = dc->outputs.main;

    for (size_t i = 0; i < 4; i++) {
        dc->signal.generate(dc);
        softClip->signal.generate(softClip);
    }

    // A sample above the threshold is limited to just below full scale.
    testAssertSamplesBelowDB(softClip->outputs.main, 0.0f, 1.0f,
        audioSettings->blockSize);
    testAssertSamplesAboveDB(softClip->outputs.main, -0.1f, 1.0f,
        audioSettings->blockSize);
}

static float_array_ptr alternatingBlock(void) {
    float_array_ptr samples = sig_AudioBlock_new(&allocator, audioSettings,
        NULL);
    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        FLOAT_ARRAY(samples)[i] = (i % 2 == 0) ? 1.0f : -1.0f;
    }

    return samples;
}

static struct sig_test_BufferPlayer* newAlternatingSource(void) {
    struct sig_Buffer* buffer = (struct sig_Buffer*) allocator.impl->malloc(
        &allocator, sizeof(struct sig_Buffer));
    buffer->length = audioSettings->blockSize;
    buffer->samples = alternatingBlock();

    return sig_test_BufferPlayer_new(&allocator, context, buffer);
}

static void generateSVF(struct sig_Signal* source,
    struct sig_dsp_SVF* svf, size_t numBlocks) {
    for (size_t i = 0; i < numBlocks; i++) {
        source->generate(source);
        svf->signal.generate(svf);
    }
}

static struct sig_dsp_SVF* newSVF(float frequency, float resonance) {
    struct sig_dsp_SVF* svf = sig_dsp_SVF_new(&allocator, context, NULL);
    svf->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);
    svf->inputs.resonance = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, resonance, NULL);

    return svf;
}

void test_sig_filter_svf_shapes(void) {
    // The shapes are weighted sums of the input (v0), band pass (v1),
    // and low pass (v2) taps, scaled by the damping k.
    float input = 1.0f;
    float band = 0.5f;
    float low = 0.25f;
    float k = 1.5f;

    TEST_ASSERT_FLOAT_WITHIN(0.0001f, input - k * band - low,
        sig_filter_svf_highPass(input, band, low, k));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, input - k * band,
        sig_filter_svf_notch(input, band, low, k));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, input - k * band - 2.0f * low,
        sig_filter_svf_peak(input, band, low, k));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, input - 2.0f * k * band,
        sig_filter_svf_allPass(input, band, low, k));
}

void test_sig_filter_SVF_generate(void) {
    struct sig_filter_SVF state;
    sig_filter_SVF_init(&state);
    sig_filter_SVF_calculateCoefficients(&state, 1000.0f, 0.5f, 44100.0f);

    // A low pass filter settles to unity gain at DC, and its band pass
    // output settles to zero.
    struct sig_filter_SVF_Taps taps;
    for (size_t i = 0; i < 4410; i++) {
        sig_filter_SVF_generate(&state, 1.0f, &taps);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, taps.low);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, taps.band);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, taps.input);
}

void test_sig_filter_SVF_calculateCoefficients_atHalfSampleRate(void) {
    struct sig_filter_SVF state;
    sig_filter_SVF_init(&state);

    // A cutoff at the Nyquist frequency is clamped just below it, so the
    // tangent stays positive and finite instead of crossing its pole.
    sig_filter_SVF_calculateCoefficients(&state, 22050.0f, 0.5f, 44100.0f);

    TEST_ASSERT_TRUE(state.a1 > 0.0f);
    TEST_ASSERT_TRUE(state.a2 > 0.0f);
    TEST_ASSERT_TRUE(state.a3 > 0.0f);
    // The clamp gives a tangent of tan(pi * 0.49), about 31.82.
    TEST_ASSERT_FLOAT_WITHIN(0.5f, 31.82f, state.a2 / state.a1);
}

void test_sig_dsp_SVF_lowPass(void) {
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    svf->inputs.source = dc->outputs.main;

    generateSVF(&dc->signal, svf, 4000);

    // A low pass filter passes DC at unity gain.
    testAssertSamplesAboveDB(svf->outputs.low, -0.1f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_lowPass_blocksHighFrequency(void) {
    struct sig_test_BufferPlayer* source = newAlternatingSource();
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    svf->inputs.source = source->outputs.main;

    generateSVF(&source->signal, svf, 4000);

    // A low pass filter strongly attenuates a signal at the Nyquist
    // frequency.
    testAssertSamplesBelowDB(svf->outputs.low, -30.0f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_highPass(void) {
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    svf->inputs.source = dc->outputs.main;

    generateSVF(&dc->signal, svf, 4000);

    // A high pass filter blocks DC.
    testAssertSamplesBelowDB(svf->outputs.high, -60.0f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_highPass_passesHighFrequency(void) {
    struct sig_test_BufferPlayer* source = newAlternatingSource();
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    svf->inputs.source = source->outputs.main;

    generateSVF(&source->signal, svf, 4000);

    // A high pass filter passes a signal at the Nyquist frequency.
    testAssertSamplesAboveDB(svf->outputs.high, -3.0f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_bandPass(void) {
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    svf->inputs.source = dc->outputs.main;

    generateSVF(&dc->signal, svf, 4000);

    // A band pass filter blocks DC.
    testAssertSamplesBelowDB(svf->outputs.band, -60.0f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_notch(void) {
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    svf->inputs.source = dc->outputs.main;

    generateSVF(&dc->signal, svf, 4000);

    // A notch filter passes DC at unity gain.
    testAssertSamplesAboveDB(svf->outputs.notch, -0.1f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_peak(void) {
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    svf->inputs.source = dc->outputs.main;

    generateSVF(&dc->signal, svf, 4000);

    // The peak response has unity magnitude at DC.
    testAssertSamplesAboveDB(svf->outputs.peak, -0.1f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_allPass(void) {
    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.5f);
    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    svf->inputs.source = dc->outputs.main;

    generateSVF(&dc->signal, svf, 4000);

    // An all pass filter passes DC at unity gain.
    testAssertSamplesAboveDB(svf->outputs.all, -0.1f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_dsp_SVF_resonance(void) {
    // Drive a low pass filter at its cutoff frequency with a sine.
    // A higher resonance produces a louder output.
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(
        &allocator, context, NULL);
    sine->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1000.0f, NULL);

    struct sig_dsp_SVF* damped = newSVF(1000.0f, 0.0f);
    damped->inputs.source = sine->outputs.main;

    struct sig_dsp_SVF* resonant = newSVF(1000.0f, 0.9f);
    resonant->inputs.source = sine->outputs.main;

    for (size_t i = 0; i < 4000; i++) {
        sine->signal.generate(sine);
        damped->signal.generate(damped);
        resonant->signal.generate(resonant);
    }

    float dampedPeak = 0.0f;
    float resonantPeak = 0.0f;
    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        float dampedSample = fabsf(FLOAT_ARRAY(damped->outputs.low)[i]);
        float resonantSample = fabsf(FLOAT_ARRAY(resonant->outputs.low)[i]);
        if (dampedSample > dampedPeak) {
            dampedPeak = dampedSample;
        }
        if (resonantSample > resonantPeak) {
            resonantPeak = resonantSample;
        }
    }

    // With a resonance of 0.0 the low pass gain at the cutoff is 0.5 (-6 dB).
    TEST_ASSERT_TRUE(dampedPeak > 0.4f && dampedPeak < 0.6f);
    // With a resonance of 0.9 the low pass gain at the cutoff is 5 (+14 dB).
    TEST_ASSERT_TRUE(resonantPeak > 4.0f && resonantPeak < 6.0f);
}

void test_sig_dsp_SVF_highResonanceIsStable(void) {
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(
        &allocator, context, NULL);
    sine->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1000.0f, NULL);

    struct sig_dsp_SVF* svf = newSVF(1000.0f, 0.99f);
    svf->inputs.source = sine->outputs.main;

    generateSVF(&sine->signal, svf, 4000);

    // The filter should be stable near maximum resonance. Its gain at the
    // centre frequency is 50 for the low, band, and high outputs, and 100 for
    // the peak output.
    testAssertBufferValuesInRange(svf->outputs.low,
        audioSettings->blockSize, -110.0f, 110.0f);
    testAssertBufferValuesInRange(svf->outputs.band,
        audioSettings->blockSize, -110.0f, 110.0f);
    testAssertBufferValuesInRange(svf->outputs.high,
        audioSettings->blockSize, -110.0f, 110.0f);
    testAssertBufferValuesInRange(svf->outputs.notch,
        audioSettings->blockSize, -110.0f, 110.0f);
    testAssertBufferValuesInRange(svf->outputs.peak,
        audioSettings->blockSize, -110.0f, 110.0f);
    testAssertBufferValuesInRange(svf->outputs.all,
        audioSettings->blockSize, -110.0f, 110.0f);
}

void test_sig_dsp_SVF_maxResonanceIsStable(void) {
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(
        &allocator, context, NULL);
    sine->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1000.0f, NULL);

    struct sig_dsp_SVF* svf = newSVF(1000.0f, 1.0f);
    svf->inputs.source = sine->outputs.main;

    // Four seconds of a sine at the cutoff frequency.
    size_t numBlocks = (size_t) (4.0f * audioSettings->sampleRate /
        (float) audioSettings->blockSize);
    generateSVF(&sine->signal, svf, numBlocks);

    // The minimum damping keeps the resonance bounded instead of growing
    // without limit.
    float peak = 0.0f;
    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        float sample = fabsf(FLOAT_ARRAY(svf->outputs.low)[i]);
        if (sample > peak) {
            peak = sample;
        }
    }
    TEST_ASSERT_TRUE(peak < 500.0f);
}

void test_sig_dsp_SVFLowPass(void) {
    struct sig_dsp_SVFLowPass* svf = sig_dsp_SVFLowPass_new(&allocator,
        context, NULL);
    svf->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1000.0f, NULL);
    svf->inputs.resonance = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);

    struct sig_dsp_ConstantValue* dc = sig_dsp_ConstantValue_new(
        &allocator, context, 1.0f, NULL);
    svf->inputs.source = dc->outputs.main;

    for (size_t i = 0; i < 4000; i++) {
        dc->signal.generate(dc);
        svf->signal.generate(svf);
    }

    // A low pass filter passes DC at unity gain.
    testAssertSamplesAboveDB(svf->outputs.main, -0.1f, 1.0f,
        audioSettings->blockSize);
}

void test_sig_filter_Ladder_generate(void) {
    struct sig_filter_Ladder state;
    sig_filter_Ladder_init(&state, 4);
    sig_filter_Ladder_calculateCoefficients(&state, 1000.0f, 44100.0f);

    // Each pole passes DC, and the input saturator limits the signal first.
    struct sig_filter_Ladder_Taps taps;
    for (size_t i = 0; i < 4410; i++) {
        sig_filter_Ladder_generate(&state, 1.0f, 0.0f, 0.5f, &taps);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.001f, sig_fastTanhf(1.0f), taps.pole4);
}

void test_sig_filter_Ladder_calcStageInput(void) {
    struct sig_filter_Ladder state;
    sig_filter_Ladder_init(&state, 4);

    // The interpolation starts at the previous input sample and moves toward
    // the current one over the sub-steps. With no resonance or passband gain,
    // the interpolated value passes through unchanged.
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
        sig_filter_Ladder_calcStageInput(&state, 1.0f, 0.0f, 0.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f,
        sig_filter_Ladder_calcStageInput(&state, 1.0f, 1.0f, 0.0f, 0.0f));
}

void test_sig_filter_Ladder_calcStages(void) {
    struct sig_filter_Ladder state;
    sig_filter_Ladder_init(&state, 4);
    sig_filter_Ladder_calculateCoefficients(&state, 1000.0f, 44100.0f);

    // Each pole passes DC, so a constant input settles at unity at every pole.
    struct sig_filter_Ladder_Taps taps;
    for (size_t i = 0; i < 4410; i++) {
        sig_filter_Ladder_calcStages(&state, 1.0f, &taps);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, taps.pole1);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, taps.pole4);
}

void test_sig_dsp_Ladder_outputs(void) {
    struct sig_dsp_Ladder* ladder = sig_dsp_Ladder_new(&allocator, context,
        NULL);
    ladder->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1000.0f, NULL);
    ladder->inputs.resonance = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.0f, NULL);

    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(
        &allocator, context, NULL);
    sine->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1000.0f, NULL);
    ladder->inputs.source = sine->outputs.main;

    for (size_t i = 0; i < 100; i++) {
        sine->signal.generate(sine);
        ladder->signal.generate(ladder);
    }

    // The ladder writes a signal to each of its three outputs.
    testAssertBufferNotSilent(&allocator, ladder->outputs.main,
        audioSettings->blockSize);
    testAssertBufferNotSilent(&allocator, ladder->outputs.twoPole,
        audioSettings->blockSize);
    testAssertBufferNotSilent(&allocator, ladder->outputs.fourPole,
        audioSettings->blockSize);
}

// The distance between two phases, wrapping around at 1.0.
float phaseDistance(float a, float b) {
    float difference = fabsf(a - b);
    return difference > 0.5f ? 1.0f - difference : difference;
}

// Advances a phase accumulator by one sample, and returns its normalized phase.
float advancePhase(uint32_t* phaseAccumulator, float frequency,
    float sampleRate) {
    sig_osc_Oscillator_accumulatePhase(phaseAccumulator, frequency,
        sampleRate);

    return sig_osc_Oscillator_normalizedPhase(*phaseAccumulator);
}

// Checks that a ratio phasor stays locked to a reference phase that runs at the
// specified frequency.
void testAssertRatioPhasorLocks(float numerator, float denominator,
    float octaves, float frequency, size_t numSamples) {
    float sampleRate = 48000.0f;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    double referenceCycles = 0.0;
    double ratio = (double) numerator / (double) denominator *
        pow(2.0, (double) octaves);
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    for (size_t i = 0; i < numSamples; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            numerator, denominator, octaves);
        double cycles = ratio * (referenceCycles + reference);
        float expected = (float) (cycles - floor(cycles));
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
            phaseDistance(expected, phase));

        float previous = reference;
        reference = advancePhase(&referenceAccumulator, frequency,
            sampleRate);
        if (reference < previous) {
            referenceCycles += 1.0;
        }
    }
}

void test_sig_osc_RatioPhasor_locksToWholeRatio(void) {
    // The phasor completes three cycles for each cycle of the reference.
    testAssertRatioPhasorLocks(3.0f, 1.0f, 0.0f, 100.0f, 48000);
}

void test_sig_osc_RatioPhasor_locksAcrossReferenceCycles(void) {
    // At 2:3, the phasor completes two cycles for every three of the reference.
    testAssertRatioPhasorLocks(2.0f, 3.0f, 0.0f, 100.0f, 48000);
    testAssertRatioPhasorLocks(7.0f, 2.0f, 0.0f, 100.0f, 48000);
    testAssertRatioPhasorLocks(1.0f, 11.0f, 0.0f, 100.0f, 48000);
}

void test_sig_osc_RatioPhasor_locksWhenTransposedByOctaves(void) {
    // Transposing by whole octaves keeps the phasor locked.
    testAssertRatioPhasorLocks(2.0f, 3.0f, 1.0f, 100.0f, 48000);
    testAssertRatioPhasorLocks(3.0f, 1.0f, -2.0f, 100.0f, 48000);
    testAssertRatioPhasorLocks(1.0f, 11.0f, -1.0f, 100.0f, 48000);
}

void test_sig_osc_RatioPhasor_followReference(void) {
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // Forward, starting from 0.0.
    TEST_ASSERT_FLOAT_WITHIN(0.000001f, 0.4f,
        sig_osc_RatioPhasor_followReference(&phasor, 0.4f));
    TEST_ASSERT_FLOAT_WITHIN(0.000001f, 0.4f,
        sig_osc_RatioPhasor_followReference(&phasor, 0.8f));

    // Forward, into the next cycle.
    TEST_ASSERT_FLOAT_WITHIN(0.000001f, 0.3f,
        sig_osc_RatioPhasor_followReference(&phasor, 0.1f));

    // Backward, into the previous cycle.
    TEST_ASSERT_FLOAT_WITHIN(0.000001f, -0.2f,
        sig_osc_RatioPhasor_followReference(&phasor, 0.9f));

    // Not moving.
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_osc_RatioPhasor_followReference(&phasor, 0.9f));
}

void test_sig_osc_RatioPhasor_glidesAfterRatioChange(void) {
    float sampleRate = 48000.0f;
    float frequency = 100.0f;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    double referenceCycles = 0.0;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);
    sig_osc_RatioPhasor_calculateCoefficient(&phasor, 0.05f, sampleRate);

    // Switch from 1:1 to 2:1 a quarter of the way through a reference cycle.
    float previousPhase = 0.0f;
    size_t switchSample = 120;
    size_t glideSamples = 2400;
    size_t halfwaySample = switchSample + glideSamples / 2;
    size_t settledSample = switchSample + glideSamples;
    for (size_t i = 0; i <= settledSample; i++) {
        float numerator = i < switchSample ? 1.0f : 2.0f;
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            numerator, 1.0f, 0.0f);
        double cycles = numerator * (referenceCycles + reference);
        float locked = (float) (cycles - floor(cycles));

        if (i == switchSample) {
            // The phase doesn't jump, even though it's now a quarter cycle away
            // from the locked phase.
            TEST_ASSERT_TRUE(phaseDistance(previousPhase, phase) < 0.01f);
            TEST_ASSERT_TRUE(phaseDistance(locked, phase) > 0.2f);
        } else if (i == halfwaySample) {
            // Halfway through the glide, the distance has fallen by 30 dB.
            TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.25f * sqrtf(0.001f),
                phaseDistance(locked, phase));
        } else if (i == settledSample) {
            // By the end, it has fallen by 60 dB.
            TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.25f * 0.001f,
                phaseDistance(locked, phase));
        }

        previousPhase = phase;
        float previous = reference;
        reference = advancePhase(&referenceAccumulator, frequency,
            sampleRate);
        if (reference < previous) {
            referenceCycles += 1.0;
        }
    }
}

void test_sig_osc_RatioPhasor_followsWithoutLocking(void) {
    float sampleRate = 48000.0f;
    float frequency = 100.0f;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    float previousReference = 0.0f;
    float previousPhase = 0.0f;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // The phasor can't lock when the numerator isn't a whole number. It still
    // moves at the ratio, even when the reference wraps.
    for (size_t i = 0; i < 4800; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            1.5f, 1.0f, 0.0f);
        if (i > 0) {
            float referenceStep = reference - previousReference;
            referenceStep -= roundf(referenceStep);
            float expected = sig_osc_Oscillator_wrapPhase(
                previousPhase + 1.5f * referenceStep);
            TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.0f,
                phaseDistance(expected, phase));
        }

        previousPhase = phase;
        previousReference = reference;
        reference = advancePhase(&referenceAccumulator, frequency,
            sampleRate);
    }
}

void test_sig_osc_RatioPhasor_followsFractionalTransposition(void) {
    float sampleRate = 48000.0f;
    float frequency = 100.0f;
    float octaves = 0.25f;
    float transposedRatio = 3.0f / 2.0f * powf(2.0f, octaves);
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    float previousReference = 0.0f;
    float previousPhase = 0.0f;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // The phasor can't lock when it's transposed by part of an octave. It still
    // moves at the transposed ratio.
    for (size_t i = 0; i < 4800; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            3.0f, 2.0f, octaves);
        if (i > 0) {
            float referenceStep = reference - previousReference;
            referenceStep -= roundf(referenceStep);
            float expected = sig_osc_Oscillator_wrapPhase(
                previousPhase + transposedRatio * referenceStep);
            TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.0f,
                phaseDistance(expected, phase));
        }

        previousPhase = phase;
        previousReference = reference;
        reference = advancePhase(&referenceAccumulator, frequency,
            sampleRate);
    }
}

void test_sig_osc_RatioPhasor_followsDenominatorBelowOne(void) {
    float sampleRate = 48000.0f;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    float previousReference = 0.0f;
    float previousPhase = 0.0f;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // The phasor can't lock when the denominator is below 1.0. It still moves
    // at the ratio.
    for (size_t i = 0; i < 48000; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            1.0f, 0.5f, 0.0f);
        if (i > 0) {
            float referenceStep = reference - previousReference;
            referenceStep -= roundf(referenceStep);
            float expected = sig_osc_Oscillator_wrapPhase(
                previousPhase + 2.0f * referenceStep);
            TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.0f,
                phaseDistance(expected, phase));
        }

        previousPhase = phase;
        previousReference = reference;
        reference = advancePhase(&referenceAccumulator, 100.0f, sampleRate);
    }
}

void test_sig_osc_RatioPhasor_locksToBackwardReference(void) {
    float sampleRate = 48000.0f;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    double referenceCycles = 0.0;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // When the reference runs backward, the phasor does too.
    for (size_t i = 0; i < 4800; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            2.0f, 3.0f, 0.0f);
        double cycles = (2.0 / 3.0) * (referenceCycles + reference);
        float expected = (float) (cycles - floor(cycles));
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
            phaseDistance(expected, phase));

        float previous = reference;
        reference = advancePhase(&referenceAccumulator, -100.0f, sampleRate);
        if (reference > previous) {
            referenceCycles -= 1.0;
        }
    }
}

void test_sig_osc_RatioPhasor_realignsAfterDenominatorChange(void) {
    float sampleRate = 48000.0f;
    float frequency = 100.0f;
    size_t cycleLength = 480;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    struct sig_osc_RatioPhasor steady;
    struct sig_osc_RatioPhasor changed;
    sig_osc_RatioPhasor_init(&steady);
    sig_osc_RatioPhasor_init(&changed);

    // Two phasors follow the same reference at 1:4. One changes to 1:3 for
    // three reference cycles, then returns to 1:4.
    size_t changeSample = 5 * cycleLength;
    size_t returnSample = changeSample + 3 * cycleLength;
    size_t numSamples = returnSample + 8 * cycleLength;
    for (size_t i = 0; i < numSamples; i++) {
        float denominator = i >= changeSample && i < returnSample ?
            3.0f : 4.0f;
        float steadyPhase = sig_osc_RatioPhasor_generate(&steady, reference,
            1.0f, 4.0f, 0.0f);
        float changedPhase = sig_osc_RatioPhasor_generate(&changed,
            reference, 1.0f, denominator, 0.0f);

        // The phasors should be aligned whenever they have the same ratio.
        if (i < changeSample || i >= returnSample) {
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                phaseDistance(steadyPhase, changedPhase));
        }

        reference = advancePhase(&referenceAccumulator, frequency,
            sampleRate);
    }
}

void test_sig_osc_RatioPhasor_followsRatioChangesWithinABlock(void) {
    float sampleRate = 48000.0f;
    float frequency = 1000.0f;
    float reference = 0.0f;
    float previousReference = 0.0f;
    float previousPhase = 0.0f;
    uint32_t referenceAccumulator = 0;
    int64_t referenceCycles = 0;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // Each row contains a numerator, a denominator, and a number of octaves.
    float ratios[9][3] = {
        {1.0f, 1.0f, 0.0f},
        {2.0f, 1.0f, 0.0f},
        {2.0f, 3.0f, 0.0f},
        {2.0f, 3.0f, 1.0f},
        {2.0f, 3.0f, -1.0f},
        {3.0f, 2.0f, -1.0f},
        {3.0f, 2.0f, 0.5f},
        {1.0f, 4.0f, 0.5f},
        {1.0f, 4.0f, 0.0f}
    };

    // Change the ratio on every sample.
    for (size_t i = 0; i < 1440; i++) {
        float numerator = ratios[i % 9][0];
        float denominator = ratios[i % 9][1];
        float octaves = ratios[i % 9][2];
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            numerator, denominator, octaves);
        double ratio = (double) numerator / (double) denominator *
            pow(2.0, (double) octaves);

        if (octaves == roundf(octaves)) {
            // With whole octaves, the phasor is locked. The period is the
            // denominator, doubled for each octave down.
            int64_t period = (int64_t) denominator;
            if (octaves < 0.0f) {
                period <<= (int64_t) -octaves;
            }
            double cycles = ratio * ((double) (referenceCycles % period) +
                (double) reference);
            float expected = (float) (cycles - floor(cycles));
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                phaseDistance(expected, phase));
        } else {
            // With part of an octave, the phasor moves at the ratio without
            // locking.
            float referenceStep = reference - previousReference;
            referenceStep -= roundf(referenceStep);
            float expected = sig_osc_Oscillator_wrapPhase(
                previousPhase + (float) ratio * referenceStep);
            TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.0f,
                phaseDistance(expected, phase));
        }

        previousPhase = phase;
        previousReference = reference;
        reference = advancePhase(&referenceAccumulator, frequency,
            sampleRate);
        if (reference < previousReference) {
            referenceCycles++;
        }
    }
}

void test_sig_osc_RatioPhasor_isAccurateWithoutLocking(void) {
    float sampleRate = 48000.0f;
    float octaves = 0.5f;
    float reference = 0.0f;
    float previousPhase = 0.0f;
    uint32_t referenceAccumulator = 0;
    double cycles = 0.0;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // In 200 seconds, a 0.5 Hz reference completes 100 cycles. At 1:64 and up
    // half an octave, the phasor completes 100 / 64 * sqrt(2).
    size_t numSamples = 9600000;
    for (size_t i = 0; i <= numSamples; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference, 1.0f,
            64.0f, octaves);
        double step = (double) phase - (double) previousPhase;
        cycles += step - round(step);
        previousPhase = phase;
        reference = advancePhase(&referenceAccumulator, 0.5f, sampleRate);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.003f, 100.0f / 64.0f * sqrtf(2.0f),
        (float) cycles);
}

void test_sig_osc_RatioPhasor_limitsFrequency(void) {
    float sampleRate = 48000.0f;
    float maxFrequency = 20000.0f;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    float previousPhase = 0.0f;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);
    sig_osc_RatioPhasor_setMaxFrequency(&phasor, maxFrequency, sampleRate);

    // At 523:1 and up five octaves, the phasor would run at about 1.7 MHz
    // without a limit.
    for (size_t i = 0; i < 4800; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            523.0f, 1.0f, 5.0f);
        if (i > 0) {
            float step = phase - previousPhase;
            if (step < 0.0f) {
                step += 1.0f;
            }
            TEST_ASSERT_FLOAT_WITHIN(0.00001f, maxFrequency / sampleRate,
                step);
        }

        previousPhase = phase;
        reference = advancePhase(&referenceAccumulator, 100.0f, sampleRate);
    }
}

void test_sig_osc_RatioPhasor_limitsToNyquistByDefault(void) {
    float sampleRate = 48000.0f;
    float reference = 0.0f;
    uint32_t referenceAccumulator = 0;
    float previousPhase = 0.0f;
    struct sig_osc_RatioPhasor phasor;
    sig_osc_RatioPhasor_init(&phasor);

    // By default, the phasor is limited to half a cycle per sample.
    for (size_t i = 0; i < 480; i++) {
        float phase = sig_osc_RatioPhasor_generate(&phasor, reference,
            523.0f, 1.0f, 5.0f);
        if (i > 0) {
            TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.5f,
                phaseDistance(previousPhase, phase));
        }

        previousPhase = phase;
        reference = advancePhase(&referenceAccumulator, 100.0f, sampleRate);
    }
}

void test_sig_osc_PeakFrequency_measuresPhaseRate(void) {
    float sampleRate = 48000.0f;
    float phase = 0.0f;
    uint32_t phaseAccumulator = 0;
    struct sig_osc_PeakFrequency peak;
    sig_osc_PeakFrequency_init(&peak);
    sig_osc_PeakFrequency_calculateCoefficient(&peak, 0.05f, sampleRate);

    // The phase ramps at a steady 1 kHz.
    for (size_t i = 0; i < 4800; i++) {
        float frequency = sig_osc_PeakFrequency_generate(&peak, phase,
            sampleRate);
        if (i > 0) {
            TEST_ASSERT_FLOAT_WITHIN(0.5f, 1000.0f, frequency);
        }
        phase = advancePhase(&phaseAccumulator, 1000.0f, sampleRate);
    }
}

void test_sig_osc_PeakFrequency_holdsAndReleasesPeak(void) {
    float sampleRate = 48000.0f;
    float release = 0.3f;
    size_t releaseSamples = 14400;
    size_t slowSample = 2400;
    float phase = 0.0f;
    uint32_t phaseAccumulator = 0;
    struct sig_osc_PeakFrequency peak;
    sig_osc_PeakFrequency_init(&peak);
    sig_osc_PeakFrequency_calculateCoefficient(&peak, release, sampleRate);

    // When the phase slows from 1 kHz to 10 Hz, the peak falls by 30 dB in half
    // the release time. It stops falling at 10 Hz.
    for (size_t i = 0; i <= slowSample + releaseSamples; i++) {
        float frequency = i < slowSample ? 1000.0f : 10.0f;
        float result = sig_osc_PeakFrequency_generate(&peak, phase,
            sampleRate);
        if (i == slowSample + releaseSamples / 2) {
            TEST_ASSERT_FLOAT_WITHIN(0.1f, 1000.0f * sqrtf(0.001f), result);
        } else if (i == slowSample + releaseSamples) {
            TEST_ASSERT_FLOAT_WITHIN(0.1f, 10.0f, result);
        }
        phase = advancePhase(&phaseAccumulator, frequency, sampleRate);
    }
}

void test_sig_detent(void) {
    // Values within the tolerance snap to the nearest whole number.
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_detent(0.004f, 0.005f));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_detent(-0.004f, 0.005f));
    TEST_ASSERT_EQUAL_FLOAT(2.0f, sig_detent(1.996f, 0.005f));
    TEST_ASSERT_EQUAL_FLOAT(-3.0f, sig_detent(-3.003f, 0.005f));

    // Other values don't change.
    TEST_ASSERT_EQUAL_FLOAT(0.006f, sig_detent(0.006f, 0.005f));
    TEST_ASSERT_EQUAL_FLOAT(-1.5f, sig_detent(-1.5f, 0.005f));
    TEST_ASSERT_EQUAL_FLOAT(2.25f, sig_detent(2.25f, 0.005f));
}

void test_sig_dsp_Detent(void) {
    struct sig_dsp_Detent* snap = sig_dsp_Detent_new(&allocator, context, NULL);
    float_array_ptr source = sig_AudioBlock_new(&allocator, audioSettings,
        NULL);
    snap->inputs.source = source;
    snap->parameters.tolerance = 0.01f;

    // Only samples within the tolerance snap to a whole number.
    float values[4] = {0.995f, 1.5f, -2.008f, 0.02f};
    float expected[4] = {1.0f, 1.5f, -2.0f, 0.02f};
    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        FLOAT_ARRAY(source)[i] = values[i % 4];
    }

    snap->signal.generate(snap);

    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        TEST_ASSERT_EQUAL_FLOAT(expected[i % 4],
            FLOAT_ARRAY(snap->outputs.main)[i]);
    }

    sig_dsp_Detent_destroy(&allocator, snap);
}

void test_sig_dsp_Phasor(void) {
    float frequency = 440.0f;
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);

    // The phase ramps from 0.0, wraps at 1.0, and continues across blocks.
    for (size_t block = 0; block < 4; block++) {
        phasor->signal.generate(phasor);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            double cycles = (double) (block * audioSettings->blockSize + i) *
                frequency / audioSettings->sampleRate;
            float expected = (float) (cycles - floor(cycles));
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, phaseDistance(expected,
                FLOAT_ARRAY(phasor->outputs.main)[i]));
        }
    }

    sig_dsp_Phasor_destroy(&allocator, phasor);
}

// Returns the number of cycles that a phasor completes in a number of samples.
double phasorCyclesAtFrequency(float frequency, size_t numSamples) {
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);
    size_t blockSize = audioSettings->blockSize;
    double cycles = 0.0;
    float previous = 0.0f;

    for (size_t block = 0; block < numSamples / blockSize; block++) {
        phasor->signal.generate(phasor);
        for (size_t i = 0; i < blockSize; i++) {
            float phase = FLOAT_ARRAY(phasor->outputs.main)[i];
            double step = (double) phase - (double) previous;
            cycles += step - round(step);
            previous = phase;
        }
    }

    sig_dsp_Phasor_destroy(&allocator, phasor);

    return cycles;
}

void test_sig_dsp_Phasor_isAccurateAtLowFrequencies(void) {
    // At 0.01 Hz, one cycle takes 100 seconds. Generate an extra block, because
    // the first output is the starting phase.
    size_t blockSize = audioSettings->blockSize;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
        (float) phasorCyclesAtFrequency(0.01f, 4800000 + blockSize));

    // The phase increment is rounded on every sample. Over 48,000,000 samples,
    // this adds up to an error of at most 0.0112 cycles.
    TEST_ASSERT_FLOAT_WITHIN(0.012f, 1.0f,
        (float) phasorCyclesAtFrequency(0.001f, 48000000 + blockSize));
}

void test_sig_dsp_Phasor_runsBackward(void) {
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, -1.0f, NULL);
    size_t blockSize = audioSettings->blockSize;
    size_t numWraps = 0;
    float previous = 0.0f;

    // At -1 Hz, the phase falls through ten cycles in ten seconds. It wraps
    // from 0.0 to just below 1.0.
    for (size_t block = 0; block < 480000 / blockSize; block++) {
        phasor->signal.generate(phasor);
        for (size_t i = 0; i < blockSize; i++) {
            float phase = FLOAT_ARRAY(phasor->outputs.main)[i];
            TEST_ASSERT_TRUE(phase >= 0.0f);
            TEST_ASSERT_TRUE(phase < 1.0f);
            if (phase > previous) {
                numWraps++;
            }
            previous = phase;
        }
    }
    TEST_ASSERT_EQUAL_size_t(10, numWraps);

    sig_dsp_Phasor_destroy(&allocator, phasor);
}

void test_sig_dsp_RatioPhasor(void) {
    float frequency = 100.0f;
    struct sig_dsp_Phasor* reference = sig_dsp_Phasor_new(&allocator,
        context, NULL);
    reference->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);

    struct sig_dsp_Value* numerator = sig_dsp_Value_new(&allocator, context,
        NULL);
    numerator->parameters.value = 2.0f;
    struct sig_dsp_RatioPhasor* phasor = sig_dsp_RatioPhasor_new(&allocator,
        context, NULL);
    phasor->inputs.reference = reference->outputs.main;
    phasor->inputs.numerator = numerator->outputs.main;
    phasor->inputs.denominator = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 3.0f, NULL);
    phasor->parameters.glide = 0.05f;

    // The phasor stays locked at 2:3 across blocks.
    size_t numBlocks = 100;
    double referenceCycles = 0.0;
    float previousReference = 0.0f;
    float previousPhase = 0.0f;
    for (size_t block = 0; block < numBlocks * 2; block++) {
        if (block == numBlocks) {
            numerator->parameters.value = 5.0f;
        }

        reference->signal.generate(reference);
        numerator->signal.generate(numerator);
        phasor->signal.generate(phasor);

        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            float referencePhase = FLOAT_ARRAY(reference->outputs.main)[i];
            if (referencePhase < previousReference) {
                referenceCycles += 1.0;
            }
            previousReference = referencePhase;

            float phase = FLOAT_ARRAY(phasor->outputs.main)[i];
            if (block < numBlocks) {
                double cycles = 2.0 / 3.0 * (referenceCycles + referencePhase);
                float expected = (float) (cycles - floor(cycles));
                TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                    phaseDistance(expected, phase));
            } else if (block == numBlocks && i == 0) {
                // The phase doesn't jump when the numerator changes.
                TEST_ASSERT_TRUE(phaseDistance(previousPhase, phase) < 0.01f);
            }
            previousPhase = phase;
        }
    }

    sig_dsp_RatioPhasor_destroy(&allocator, phasor);
    sig_dsp_Phasor_destroy(&allocator, reference);
}

void test_sig_dsp_RatioPhasor_transposesByOctaves(void) {
    float frequency = 100.0f;
    struct sig_dsp_Phasor* reference = sig_dsp_Phasor_new(&allocator,
        context, NULL);
    reference->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);

    struct sig_dsp_RatioPhasor* phasor = sig_dsp_RatioPhasor_new(&allocator,
        context, NULL);
    phasor->inputs.reference = reference->outputs.main;
    phasor->inputs.numerator = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 2.0f, NULL);
    phasor->inputs.denominator = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 3.0f, NULL);
    phasor->inputs.octaves = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1.0f, NULL);

    // Transposing 2:3 up an octave locks the phasor at 4:3.
    double referenceCycles = 0.0;
    float previousReference = 0.0f;
    for (size_t block = 0; block < 100; block++) {
        reference->signal.generate(reference);
        phasor->signal.generate(phasor);

        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            float referencePhase = FLOAT_ARRAY(reference->outputs.main)[i];
            if (referencePhase < previousReference) {
                referenceCycles += 1.0;
            }
            previousReference = referencePhase;

            double cycles = 4.0 / 3.0 * (referenceCycles + referencePhase);
            float expected = (float) (cycles - floor(cycles));
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, phaseDistance(expected,
                FLOAT_ARRAY(phasor->outputs.main)[i]));
        }
    }

    sig_dsp_RatioPhasor_destroy(&allocator, phasor);
    sig_dsp_Phasor_destroy(&allocator, reference);
}

void test_sig_dsp_RatioPhasor_limitsFrequency(void) {
    float maxFrequency = 10000.0f;
    struct sig_dsp_Phasor* reference = sig_dsp_Phasor_new(&allocator,
        context, NULL);
    reference->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 100.0f, NULL);

    struct sig_dsp_RatioPhasor* phasor = sig_dsp_RatioPhasor_new(&allocator,
        context, NULL);
    phasor->inputs.reference = reference->outputs.main;
    phasor->inputs.numerator = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 523.0f, NULL);
    phasor->inputs.octaves = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 5.0f, NULL);
    phasor->parameters.maxFrequency = maxFrequency;

    // Without a limit, the phasor would run at about 1.7 MHz.
    float expectedStep = maxFrequency / audioSettings->sampleRate;
    float previousPhase = 0.0f;
    for (size_t block = 0; block < 4; block++) {
        reference->signal.generate(reference);
        phasor->signal.generate(phasor);

        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            float phase = FLOAT_ARRAY(phasor->outputs.main)[i];
            if (block > 0 || i > 0) {
                float step = phase - previousPhase;
                if (step < 0.0f) {
                    step += 1.0f;
                }
                TEST_ASSERT_FLOAT_WITHIN(0.00001f, expectedStep, step);
            }
            previousPhase = phase;
        }
    }

    sig_dsp_RatioPhasor_destroy(&allocator, phasor);
    sig_dsp_Phasor_destroy(&allocator, reference);
}

void test_sig_dsp_RatioPhasor_limitsToHalfSampleRateByDefault(void) {
    struct sig_dsp_Phasor* reference = sig_dsp_Phasor_new(&allocator,
        context, NULL);
    reference->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 100.0f, NULL);
    struct sig_dsp_RatioPhasor* phasor = sig_dsp_RatioPhasor_new(&allocator,
        context, NULL);
    phasor->inputs.reference = reference->outputs.main;
    phasor->inputs.numerator = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 16736.0f, NULL);

    reference->signal.generate(reference);
    phasor->signal.generate(phasor);

    // Without a limit, the phasor would run at about 1.7 MHz.
    for (size_t i = 1; i < audioSettings->blockSize; i++) {
        TEST_ASSERT_FLOAT_WITHIN(0.00001f, 0.5f,
            phaseDistance(FLOAT_ARRAY(phasor->outputs.main)[i - 1],
                FLOAT_ARRAY(phasor->outputs.main)[i]));
    }
}

void test_sig_dsp_WavetableReader(void) {
    struct sig_Buffer* sineTable = newSineTable(4096);
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 440.0f, NULL);

    struct sig_dsp_WavetableReader* reader = sig_dsp_WavetableReader_new(
        &allocator, context, NULL);
    reader->wavetable = sineTable;
    reader->inputs.phase = phasor->outputs.main;
    reader->inputs.phaseOffset = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.25f, NULL);
    reader->inputs.mul = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    reader->inputs.add = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.1f, NULL);

    // The phase offset is added before reading the table. The gain and offset
    // are applied afterwards.
    for (size_t block = 0; block < 4; block++) {
        phasor->signal.generate(phasor);
        reader->signal.generate(reader);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            float phase = FLOAT_ARRAY(phasor->outputs.main)[i];
            float expected = 0.5f * sinf(sig_TWOPI * (phase + 0.25f)) + 0.1f;
            TEST_ASSERT_FLOAT_WITHIN(0.001f, expected,
                FLOAT_ARRAY(reader->outputs.main)[i]);
        }
    }

    sig_dsp_WavetableReader_destroy(&allocator, reader);
    sig_dsp_Phasor_destroy(&allocator, phasor);
    sig_Buffer_destroy(&allocator, sineTable);
}

void test_sig_dsp_AdditiveWavetableBankReader(void) {
    struct sig_AdditiveWavetableBank* bank = newStandardWavetableBank(10,
        2048, 20.0f, 20000.0f, sig_HarmonicTaper_NONE);
    float sawIndex = sig_osc_WavetableBank_tableIndex(
        sig_StandardWaveform_SAW, sig_StandardWaveform_COUNT);
    struct sig_dsp_Value* frequency = sig_dsp_Value_new(&allocator, context,
        NULL);
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = frequency->outputs.main;

    struct sig_dsp_AdditiveWavetableBankReader* reader =
        sig_dsp_AdditiveWavetableBankReader_new(&allocator, context, NULL);
    reader->wavetables = bank;
    reader->inputs.phase = phasor->outputs.main;
    reader->inputs.tableIndex = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, sawIndex, NULL);

    // The output is band-limited for the phase's current frequency, even when
    // it falls or is negative.
    float frequencies[6] = {100.0f, 5000.0f, 1234.0f, 30.0f, 15000.0f,
        -440.0f};
    for (size_t f = 0; f < 6; f++) {
        frequency->parameters.value = frequencies[f];
        float level = sig_AdditiveWavetableBank_levelForFrequency(bank,
            frequencies[f]);
        for (size_t block = 0; block < 4; block++) {
            frequency->signal.generate(frequency);
            phasor->signal.generate(phasor);
            reader->signal.generate(reader);
            // A new frequency first affects the phase on the second sample.
            for (size_t i = block == 0 ? 1 : 0; i < audioSettings->blockSize;
                i++) {
                float phase = FLOAT_ARRAY(phasor->outputs.main)[i];
                float expected = sig_AdditiveWavetableBank_readLinearAtPhase(
                    bank, level, (float) sig_StandardWaveform_SAW, phase);
                TEST_ASSERT_FLOAT_WITHIN(0.001f, expected,
                    FLOAT_ARRAY(reader->outputs.main)[i]);
            }
        }
    }

    sig_dsp_AdditiveWavetableBankReader_destroy(&allocator, reader);
    sig_dsp_Phasor_destroy(&allocator, phasor);
    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

// Measures the mean output of a carrier whose phase is modulated by a sine,
// with both following the same phasor. The modulator changes from 2:1 to 1:1
// partway through a cycle, and the mean is measured after its glide has
// finished.
float meanOfPhaseLockedModulation(struct sig_AdditiveWavetableBank* bank,
    struct sig_Buffer* sineTable, float tableIndex, float index) {
    float frequency = 50.0f;
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);

    struct sig_dsp_Value* numerator = sig_dsp_Value_new(&allocator, context,
        NULL);
    numerator->parameters.value = 2.0f;
    struct sig_dsp_RatioPhasor* ratio = sig_dsp_RatioPhasor_new(&allocator,
        context, NULL);
    ratio->inputs.reference = phasor->outputs.main;
    ratio->inputs.numerator = numerator->outputs.main;
    ratio->parameters.glide = 0.05f;

    struct sig_dsp_WavetableReader* modulator = sig_dsp_WavetableReader_new(
        &allocator, context, NULL);
    modulator->wavetable = sineTable;
    modulator->inputs.phase = ratio->outputs.main;
    modulator->inputs.mul = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, index, NULL);

    struct sig_dsp_AdditiveWavetableBankReader* carrier =
        sig_dsp_AdditiveWavetableBankReader_new(&allocator, context, NULL);
    carrier->wavetables = bank;
    carrier->inputs.phase = phasor->outputs.main;
    carrier->inputs.phaseOffset = modulator->outputs.main;
    carrier->inputs.tableIndex = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, tableIndex, NULL);
    carrier->parameters.peakRelease = 1.0f;

    size_t blocksPerSecond = (size_t) (audioSettings->sampleRate /
        (float) audioSettings->blockSize);
    size_t blocksPerQuarterCycle = (size_t) (audioSettings->sampleRate /
        (4.0f * frequency * (float) audioSettings->blockSize));
    size_t switchBlock = blocksPerSecond / 2 + blocksPerQuarterCycle;
    double sum = 0.0;
    size_t numSamples = 0;
    for (size_t block = 0; block < blocksPerSecond * 2; block++) {
        if (block == switchBlock) {
            numerator->parameters.value = 1.0f;
        }

        phasor->signal.generate(phasor);
        numerator->signal.generate(numerator);
        ratio->signal.generate(ratio);
        modulator->signal.generate(modulator);
        carrier->signal.generate(carrier);

        if (block >= blocksPerSecond) {
            for (size_t i = 0; i < audioSettings->blockSize; i++) {
                sum += FLOAT_ARRAY(carrier->outputs.main)[i];
                numSamples++;
            }
        }
    }

    sig_dsp_AdditiveWavetableBankReader_destroy(&allocator, carrier);
    sig_dsp_WavetableReader_destroy(&allocator, modulator);
    sig_dsp_RatioPhasor_destroy(&allocator, ratio);
    sig_dsp_Phasor_destroy(&allocator, phasor);

    return (float) (sum / (double) numSamples);
}

void test_sig_dsp_AdditiveWavetableBankReader_holdsPeak(void) {
    struct sig_AdditiveWavetableBank* bank = newStandardWavetableBank(10,
        2048, 20.0f, 20000.0f, sig_HarmonicTaper_NONE);
    float sawIndex = sig_osc_WavetableBank_tableIndex(
        sig_StandardWaveform_SAW, sig_StandardWaveform_COUNT);
    struct sig_dsp_Value* frequency = sig_dsp_Value_new(&allocator, context,
        NULL);
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = frequency->outputs.main;

    struct sig_dsp_AdditiveWavetableBankReader* reader =
        sig_dsp_AdditiveWavetableBankReader_new(&allocator, context, NULL);
    reader->wavetables = bank;
    reader->inputs.phase = phasor->outputs.main;
    reader->inputs.tableIndex = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, sawIndex, NULL);
    reader->parameters.peakRelease = 10.0f;

    // With a long release time, the output stays band-limited for the peak
    // frequency after the phase slows down.
    float peakFrequency = 5000.0f;
    float level = sig_AdditiveWavetableBank_levelForFrequency(bank,
        peakFrequency);
    for (size_t block = 0; block < 4; block++) {
        frequency->parameters.value = block < 2 ? peakFrequency : 100.0f;
        frequency->signal.generate(frequency);
        phasor->signal.generate(phasor);
        reader->signal.generate(reader);
        // The frequency can't be measured until the second sample.
        for (size_t i = block == 0 ? 1 : 0; i < audioSettings->blockSize;
            i++) {
            float phase = FLOAT_ARRAY(phasor->outputs.main)[i];
            float expected = sig_AdditiveWavetableBank_readLinearAtPhase(
                bank, level, (float) sig_StandardWaveform_SAW, phase);
            TEST_ASSERT_FLOAT_WITHIN(0.001f, expected,
                FLOAT_ARRAY(reader->outputs.main)[i]);
        }
    }

    sig_dsp_AdditiveWavetableBankReader_destroy(&allocator, reader);
    sig_dsp_Phasor_destroy(&allocator, phasor);
    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_dsp_RatioPhasor_phaseModulationHasNoDC(void) {
    struct sig_AdditiveWavetableBank* bank = newStandardWavetableBank(10,
        2048, 20.0f, 2000.0f, sig_HarmonicTaper_LANCZOS);
    struct sig_Buffer* sineTable = newSineTable(2048);
    float shapes[2] = {
        sig_osc_WavetableBank_tableIndex(sig_StandardWaveform_SINE,
            sig_StandardWaveform_COUNT),
        sig_osc_WavetableBank_tableIndex(sig_StandardWaveform_SQUARE,
            sig_StandardWaveform_COUNT)
    };
    float indices[2] = {0.3f, 0.45f};

    // When a carrier and modulator run independently at 1:1, phase modulation
    // can produce DC of up to about 0.6 for a sine and 0.7 for a square.
    // Locking their phases removes it.
    for (size_t shape = 0; shape < 2; shape++) {
        for (size_t i = 0; i < 2; i++) {
            float mean = meanOfPhaseLockedModulation(bank, sineTable,
                shapes[shape], indices[i]);
            TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, mean);
        }
    }

    sig_Buffer_destroy(&allocator, sineTable);
    sig_AdditiveWavetableBank_destroy(&allocator, bank);
}

void test_sig_dsp_WavetableBankReader(void) {
    size_t tableLength = 2048;
    struct sig_WavetableBank* bank = sig_WavetableBank_new(&allocator, 2,
        tableLength, NULL);
    sig_Buffer_fillWithWaveform(bank->waves[0], sig_waveform_sine,
        tableLength, 0.0f, 1.0f);
    sig_Buffer_fillWithWaveform(bank->waves[1], sig_waveform_triangle,
        tableLength, 0.0f, 1.0f);

    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    phasor->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 440.0f, NULL);

    struct sig_dsp_WavetableBankReader* reader =
        sig_dsp_WavetableBankReader_new(&allocator, context, NULL);
    reader->wavetables = bank;
    reader->inputs.phase = phasor->outputs.main;
    reader->inputs.phaseOffset = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.25f, NULL);
    reader->inputs.tableIndex = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.25f, NULL);
    reader->inputs.mul = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    reader->inputs.add = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.1f, NULL);

    // In a bank of two tables, an index of 0.25 is halfway between the first
    // and the second.
    for (size_t block = 0; block < 4; block++) {
        phasor->signal.generate(phasor);
        reader->signal.generate(reader);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            float phase = FLOAT_ARRAY(phasor->outputs.main)[i] + 0.25f;
            phase -= floorf(phase);
            float radians = sig_TWOPI * phase;
            float mixed = 0.5f * sig_waveform_sine(radians) +
                0.5f * sig_waveform_triangle(radians);
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5f * mixed + 0.1f,
                FLOAT_ARRAY(reader->outputs.main)[i]);
        }
    }

    sig_dsp_WavetableBankReader_destroy(&allocator, reader);
    sig_dsp_Phasor_destroy(&allocator, phasor);
    sig_WavetableBank_destroy(&allocator, bank);
}

#define CLOCK_PULSE_WIDTH 5

// Returns one sample of a clock that pulses at each sample in pulseStarts.
float clockPulse(size_t sample, const size_t* pulseStarts,
    size_t numPulses) {
    for (size_t i = 0; i < numPulses; i++) {
        if (sample >= pulseStarts[i] &&
            sample < pulseStarts[i] + CLOCK_PULSE_WIDTH) {
            return 1.0f;
        }
    }

    return 0.0f;
}

void test_sig_osc_ClockPhasor_followsPulses(void) {
    struct sig_osc_ClockPhasor phasor;
    sig_osc_ClockPhasor_init(&phasor);
    size_t period = 100;

    // The phasor starts at the second pulse, once it can measure the period.
    // From then on, it wraps at each pulse.
    for (size_t n = 0; n < period * 10; n++) {
        float pulse = n % period < CLOCK_PULSE_WIDTH ? 1.0f : 0.0f;
        float phase = sig_osc_ClockPhasor_generate(&phasor, pulse, 0.5f);
        float expected = n < period ? 0.0f :
            (float) ((n - period) % period) / (float) period;
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
            phaseDistance(expected, phase));
    }
}

void test_sig_osc_ClockPhasor_spreadsCorrection(void) {
    struct sig_osc_ClockPhasor phasor;
    sig_osc_ClockPhasor_init(&phasor);

    // The clock speeds up from a period of 100 samples to 80.
    size_t pulseStarts[9] = {0, 100, 200, 300, 400, 480, 560, 640, 720};
    float previousPhase = 0.0f;

    for (size_t n = 0; n < 800; n++) {
        float phase = sig_osc_ClockPhasor_generate(&phasor,
            clockPulse(n, pulseStarts, 9), 0.5f);

        if (n == 480) {
            // The pulse arrives 0.2 cycles early.
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                phaseDistance(0.8f, phase));
        }

        // The phasor catches up gradually over the next period, advancing 1.2
        // cycles in 80 samples.
        TEST_ASSERT_TRUE(phaseDistance(previousPhase, phase) <=
            1.2f / 80.0f + 0.0001f);

        // It has caught up by the next pulse.
        if (n >= 560) {
            float expected = (float) ((n - 560) % 80) / 80.0f;
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                phaseDistance(expected, phase));
        }

        previousPhase = phase;
    }
}

void test_sig_osc_ClockPhasor_slowsWithoutJumping(void) {
    struct sig_osc_ClockPhasor phasor;
    sig_osc_ClockPhasor_init(&phasor);

    // The clock slows down from a period of 100 samples to 120.
    size_t pulseStarts[8] = {0, 100, 200, 300, 400, 520, 640, 760};
    float previousPhase = 0.0f;

    for (size_t n = 0; n < 880; n++) {
        float phase = sig_osc_ClockPhasor_generate(&phasor,
            clockPulse(n, pulseStarts, 8), 0.5f);

        if (n == 520) {
            // The pulse arrives 0.2 cycles late.
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                phaseDistance(0.2f, phase));
        }

        // The phasor slows down instead of moving backward, advancing 0.8
        // cycles in the next 120 samples.
        float step = phase - previousPhase;
        if (step < 0.0f) {
            step += 1.0f;
        }
        TEST_ASSERT_TRUE(step <= 0.01f + 0.0001f);

        if (n >= 640) {
            float expected = (float) ((n - 640) % 120) / 120.0f;
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                phaseDistance(expected, phase));
        }

        previousPhase = phase;
    }
}

void test_sig_osc_ClockPhasor_keepsFrequencyWhenPulsesStop(void) {
    struct sig_osc_ClockPhasor phasor;
    sig_osc_ClockPhasor_init(&phasor);

    // The pulses stop after the sixth.
    size_t pulseStarts[6] = {0, 100, 200, 300, 400, 500};

    // The phasor continues at the clock's last frequency.
    for (size_t n = 0; n < 2000; n++) {
        float phase = sig_osc_ClockPhasor_generate(&phasor,
            clockPulse(n, pulseStarts, 6), 0.5f);
        if (n >= 100) {
            float expected = (float) ((n - 100) % 100) / 100.0f;
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f,
                phaseDistance(expected, phase));
        }
    }
}

void test_sig_osc_ClockPhasor_followsSlowClock(void) {
    struct sig_osc_ClockPhasor phasor;
    sig_osc_ClockPhasor_init(&phasor);

    // A 0.5 Hz clock at 48 kHz, for 20 seconds.
    size_t period = 96000;
    size_t numPulses = 10;

    for (size_t n = 0; n < period * numPulses; n++) {
        float pulse = n % period < CLOCK_PULSE_WIDTH ? 1.0f : 0.0f;
        float phase = sig_osc_ClockPhasor_generate(&phasor, pulse, 0.5f);

        // After the fourth pulse, the phasor wraps at each pulse.
        if (n % period == 0 && n / period >= 4) {
            TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,
                phaseDistance(0.0f, phase));
        }
    }
}

void test_sig_osc_ClockPhasor_followsVerySlowClock(void) {
    struct sig_osc_ClockPhasor phasor;
    sig_osc_ClockPhasor_init(&phasor);

    // A 0.01 Hz clock at 48 kHz, for 600 seconds.
    size_t period = 4800000;
    size_t numPulses = 6;

    for (size_t n = 0; n < period * numPulses; n++) {
        float pulse = n % period < CLOCK_PULSE_WIDTH ? 1.0f : 0.0f;
        float phase = sig_osc_ClockPhasor_generate(&phasor, pulse, 0.5f);

        // After the fourth pulse, the phasor wraps at each pulse. Rounding adds
        // up to an error of about 0.0011 cycles over one period.
        if (n % period == 0 && n / period >= 4) {
            TEST_ASSERT_FLOAT_WITHIN(0.002f, 0.0f,
                phaseDistance(0.0f, phase));
        }
    }
}

void test_sig_dsp_ClockPhasor(void) {
    struct sig_dsp_ClockPhasor* phasor = sig_dsp_ClockPhasor_new(&allocator,
        context, NULL);
    float_array_ptr pulse = sig_AudioBlock_new(&allocator, audioSettings, NULL);
    phasor->inputs.pulse = pulse;
    size_t period = 100;
    size_t blockSize = audioSettings->blockSize;

    // The phasor follows the pulses across blocks, starting at the second one.
    for (size_t block = 0; block < 20; block++) {
        for (size_t i = 0; i < blockSize; i++) {
            size_t n = block * blockSize + i;
            FLOAT_ARRAY(pulse)[i] = n % period < CLOCK_PULSE_WIDTH ?
                1.0f : 0.0f;
        }

        phasor->signal.generate(phasor);

        for (size_t i = 0; i < blockSize; i++) {
            size_t n = block * blockSize + i;
            float expected = n < period ? 0.0f :
                (float) ((n - period) % period) / (float) period;
            TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, phaseDistance(expected,
                FLOAT_ARRAY(phasor->outputs.main)[i]));
        }
    }

    sig_dsp_ClockPhasor_destroy(&allocator, phasor);
}

void test_sig_dsp_Sequencer_stepsInOrder(void) {
    // With 1-sample steps, the output advances one value per sample,
    // cycling through all values when looping.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 9;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float oneSampleDur = 1.0f / localSettings->sampleRate;
    float durations[3] = {oneSampleDur, oneSampleDur, oneSampleDur};
    float values[3] = {1.0f, 2.0f, 3.0f};
    struct sig_Buffer durationsBuffer = {.length = 3, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 3, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;

    seq->signal.generate(seq);

    float expected[9] = {1, 2, 3, 1, 2, 3, 1, 2, 3};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(seq->outputs.main), 9);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_dsp_Sequencer_stepDuration(void) {
    // Each step's value should be held for the correct number of samples.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 8;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float twoSampleDur = 2.0f / localSettings->sampleRate;
    float durations[2] = {twoSampleDur, twoSampleDur};
    float values[2] = {1.0f, 2.0f};
    struct sig_Buffer durationsBuffer = {.length = 2, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 2, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;

    seq->signal.generate(seq);

    float expected[8] = {1, 1, 2, 2, 1, 1, 2, 2};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(seq->outputs.main), 8);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_dsp_Sequencer_looping(void) {
    // When the sequencer loops, the output cycles through values
    // in order indefinitely.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 8;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float oneSampleDur = 1.0f / localSettings->sampleRate;
    float durations[2] = {oneSampleDur, oneSampleDur};
    float values[2] = {3.0f, 7.0f};
    struct sig_Buffer durationsBuffer = {.length = 2, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 2, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->parameters.loop = 1.0f;
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;

    seq->signal.generate(seq);

    float expected[8] = {3, 7, 3, 7, 3, 7, 3, 7};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(seq->outputs.main), 8);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_dsp_Sequencer_noLoop(void) {
    // With loop disabled,
    // the output should go silent after the last step ends.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 6;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float oneSampleDur = 1.0f / localSettings->sampleRate;
    float durations[2] = {oneSampleDur, oneSampleDur};
    float values[2] = {1.0f, 2.0f};
    struct sig_Buffer durationsBuffer = {.length = 2, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 2, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;
    seq->parameters.loop = 0.0f;

    seq->signal.generate(seq);

    float expected[6] = {1, 2, 0, 0, 0, 0};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(seq->outputs.main), 6);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_dsp_Sequencer_holdLastValue(void) {
    // With holdLastValue enabled and loop disabled,
    // the last value should be held after the sequence ends,
    // rather than going silent.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 6;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float oneSampleDur = 1.0f / localSettings->sampleRate;
    float durations[2] = {oneSampleDur, oneSampleDur};
    float values[2] = {1.0f, 2.0f};
    struct sig_Buffer durationsBuffer = {.length = 2, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 2, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;
    seq->parameters.loop = 0.0f;
    seq->parameters.holdLastValue = 1.0f;

    seq->signal.generate(seq);

    float expected[6] = {1, 2, 2, 2, 2, 2};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(seq->outputs.main), 6);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_dsp_Sequencer_resetOnNext(void) {
    // With resetOnNext enabled,
    // the first sample of each step is zero.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 8;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float twoSampleDur = 2.0f / localSettings->sampleRate;
    float durations[2] = {twoSampleDur, twoSampleDur};
    float values[2] = {1.0f, 2.0f};
    struct sig_Buffer durationsBuffer = {.length = 2, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 2, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;
    seq->parameters.resetOnNext = 1.0f;

    seq->signal.generate(seq);

    float expected[8] = {0, 1, 0, 2, 0, 1, 0, 2};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(seq->outputs.main), 8);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_dsp_Sequencer_indexOutput(void) {
    // The index output should reflect the current step index,
    // cycling alongside the main output values.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 9;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float oneSampleDur = 1.0f / localSettings->sampleRate;
    float durations[3] = {oneSampleDur, oneSampleDur, oneSampleDur};
    float values[3] = {1.0f, 2.0f, 3.0f};
    struct sig_Buffer durationsBuffer = {.length = 3, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 3, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;

    seq->signal.generate(seq);

    float expectedMain[9]  = {1, 2, 3, 1, 2, 3, 1, 2, 3};
    float expectedIndex[9] = {0, 1, 2, 0, 1, 2, 0, 1, 2};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expectedMain,
        FLOAT_ARRAY(seq->outputs.main), 9);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expectedIndex,
        FLOAT_ARRAY(seq->outputs.index), 9);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_dsp_Sequencer_invalidSequence(void) {
    // Mismatched durations and values lengths should produce silence.
    struct sig_AudioSettings* localSettings = sig_AudioSettings_new(&allocator,
        NULL);
    localSettings->blockSize = 8;
    struct sig_SignalContext* localContext =
        sig_SignalContext_new(&allocator, localSettings, NULL);

    float oneSampleDur = 1.0f / localSettings->sampleRate;
    float durations[2] = {oneSampleDur, oneSampleDur};
    float values[3] = {1.0f, 2.0f, 3.0f};
    struct sig_Buffer durationsBuffer = {.length = 2, .samples = durations};
    struct sig_Buffer valuesBuffer = {.length = 3, .samples = values};

    struct sig_dsp_Sequencer* seq =
        sig_dsp_Sequencer_new(&allocator, localContext, NULL);
    seq->durations = &durationsBuffer;
    seq->values = &valuesBuffer;

    seq->signal.generate(seq);

    float expected[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(seq->outputs.main), 8);

    sig_dsp_Sequencer_destroy(&allocator, seq);
}

void test_sig_filter_allpass_impulseResponse(void) {
    // The section (a + z^-1) / (1 + a * z^-1) has the impulse response
    // h[0] = a and h[n] = (1 - a^2) * (-a)^(n - 1) for n >= 1.
    float a = 0.6f;
    float previousX = 0.0f;
    float previousY = 0.0f;

    for (size_t n = 0; n < 32; n++) {
        float x = n == 0 ? 1.0f : 0.0f;
        float expected = n == 0 ? a :
            (1.0f - a * a) * powf(-a, (float) (n - 1));

        float y = sig_filter_allpass(x, previousX, previousY, a);

        TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected, y);
        previousX = x;
        previousY = y;
    }
}

#define HALFBAND_TEST_LENGTH 64
#define OVERSAMPLING_TEST_LENGTH 256
#define OVERSAMPLING_TEST_MAX_LENGTH (16 * OVERSAMPLING_TEST_LENGTH)
#define HALFBAND_TEST_MAX_TAPS 17
#define HALFBAND_TEST_MAX_HISTORY (2 * HALFBAND_TEST_MAX_TAPS - 1)
#define HALFBAND_TEST_NUM_FIR_STAGES (2 * sig_OVERSAMPLING_MAX_STAGES)

// Returns one stage of the two FIR designs, which together have tables of
// 2 to 17 values.
const struct sig_filter_HalfbandStage* halfbandFIRTestStage(size_t i) {
    const struct sig_filter_OversamplingDesign* design = i <
        sig_OVERSAMPLING_MAX_STAGES ? &sig_oversampling_fir60 :
        &sig_oversampling_fir90;

    return &design->stages[i % sig_OVERSAMPLING_MAX_STAGES];
}

// Writes the 4M - 1 taps of the half-band FIR filter described by
// a table of M values.
void halfbandFIRTaps(const struct sig_filter_HalfbandStage* stage,
    double* taps) {
    size_t numTaps = stage->numCoefficients;
    size_t centre = 2 * numTaps - 1;

    for (size_t i = 0; i < 4 * numTaps - 1; i++) {
        taps[i] = 0.0;
    }

    taps[centre] = 0.5;
    for (size_t k = 0; k < numTaps; k++) {
        taps[centre + 2 * k + 1] = 0.5 * (double) stage->coefficients[k];
        taps[centre - 2 * k - 1] = 0.5 * (double) stage->coefficients[k];
    }
}

// Inserts a zero after each input sample, then convolves the result with twice
// the stage's half-band filter. Writes 2 * length samples.
void referenceHalfbandFIRInterpolate(
    const struct sig_filter_HalfbandStage* stage, const double* in,
    size_t length, double* out) {
    double taps[4 * HALFBAND_TEST_MAX_TAPS - 1];
    size_t numFilterTaps = 4 * stage->numCoefficients - 1;
    halfbandFIRTaps(stage, taps);

    for (size_t n = 0; n < 2 * length; n++) {
        double sum = 0.0;
        for (size_t i = 0; i < numFilterTaps && i <= n; i++) {
            if ((n - i) % 2 == 0) {
                sum += 2.0 * taps[i] * in[(n - i) / 2];
            }
        }
        out[n] = sum;
    }
}

void test_sig_filter_halfbandFIR_interpolate_matchesConvolution(void) {
    for (size_t i = 0; i < HALFBAND_TEST_NUM_FIR_STAGES; i++) {
        const struct sig_filter_HalfbandStage* stage =
            halfbandFIRTestStage(i);
        size_t historyLength = 2 * stage->numCoefficients - 1;
        float line[HALFBAND_TEST_MAX_HISTORY + HALFBAND_TEST_LENGTH];
        float actual[2 * HALFBAND_TEST_LENGTH];
        double in[HALFBAND_TEST_LENGTH];
        double expected[2 * HALFBAND_TEST_LENGTH];
        sig_fillWithSilence(line, historyLength);
        fillWithNoise(&line[historyLength], HALFBAND_TEST_LENGTH, 1);
        for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
            in[n] = (double) line[historyLength + n];
        }
        referenceHalfbandFIRInterpolate(stage, in, HALFBAND_TEST_LENGTH,
            expected);

        sig_filter_halfbandFIR_interpolate(stage->coefficients,
            stage->numCoefficients, line, HALFBAND_TEST_LENGTH, actual);

        for (size_t n = 0; n < 2 * HALFBAND_TEST_LENGTH; n++) {
            TEST_ASSERT_FLOAT_WITHIN(2e-6f, (float) expected[n], actual[n]);
        }
    }
}

// Convolves 2 * length input samples with the stage's half-band filter, then
// discards every second result. Writes length samples.
void referenceHalfbandFIRDecimate(
    const struct sig_filter_HalfbandStage* stage, const double* in,
    size_t length, double* out) {
    double taps[4 * HALFBAND_TEST_MAX_TAPS - 1];
    size_t numFilterTaps = 4 * stage->numCoefficients - 1;
    halfbandFIRTaps(stage, taps);

    for (size_t n = 0; n < length; n++) {
        double sum = 0.0;
        for (size_t i = 0; i < numFilterTaps && i <= 2 * n; i++) {
            sum += taps[i] * in[2 * n - i];
        }
        out[n] = sum;
    }
}

void test_sig_filter_halfbandFIR_decimate_matchesConvolution(void) {
    for (size_t i = 0; i < HALFBAND_TEST_NUM_FIR_STAGES; i++) {
        const struct sig_filter_HalfbandStage* stage =
            halfbandFIRTestStage(i);
        size_t evenHistoryLength = 2 * stage->numCoefficients - 1;
        size_t oddHistoryLength = stage->numCoefficients;
        float noise[2 * HALFBAND_TEST_LENGTH];
        float evenLine[HALFBAND_TEST_MAX_HISTORY + HALFBAND_TEST_LENGTH];
        float oddLine[HALFBAND_TEST_MAX_TAPS + HALFBAND_TEST_LENGTH];
        float actual[HALFBAND_TEST_LENGTH];
        double in[2 * HALFBAND_TEST_LENGTH];
        double expected[HALFBAND_TEST_LENGTH];
        fillWithNoise(noise, 2 * HALFBAND_TEST_LENGTH, 2);
        sig_fillWithSilence(evenLine, evenHistoryLength);
        sig_fillWithSilence(oddLine, oddHistoryLength);
        for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
            evenLine[evenHistoryLength + n] = noise[2 * n];
            oddLine[oddHistoryLength + n] = noise[2 * n + 1];
            in[2 * n] = (double) noise[2 * n];
            in[2 * n + 1] = (double) noise[2 * n + 1];
        }
        referenceHalfbandFIRDecimate(stage, in, HALFBAND_TEST_LENGTH,
            expected);

        sig_filter_halfbandFIR_decimate(stage->coefficients,
            stage->numCoefficients, evenLine, oddLine, HALFBAND_TEST_LENGTH,
            actual);

        for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
            TEST_ASSERT_FLOAT_WITHIN(2e-6f, (float) expected[n], actual[n]);
        }
    }
}

void test_sig_filter_halfbandFIR_perSampleCalls(void) {
    const struct sig_filter_HalfbandStage* stage =
        &sig_oversampling_fir90.stages[0];
    size_t numTaps = stage->numCoefficients;
    float evenLine[HALFBAND_TEST_MAX_HISTORY + HALFBAND_TEST_LENGTH];
    float oddLine[HALFBAND_TEST_MAX_TAPS + HALFBAND_TEST_LENGTH];
    float interpolatedBlock[2 * HALFBAND_TEST_LENGTH];
    float interpolatedSamples[2 * HALFBAND_TEST_LENGTH];
    float decimatedBlock[HALFBAND_TEST_LENGTH];
    float decimatedSamples[HALFBAND_TEST_LENGTH];
    fillWithNoise(evenLine, HALFBAND_TEST_MAX_HISTORY + HALFBAND_TEST_LENGTH,
        3);
    fillWithNoise(oddLine, HALFBAND_TEST_MAX_TAPS + HALFBAND_TEST_LENGTH, 4);
    sig_filter_halfbandFIR_interpolate(stage->coefficients, numTaps,
        evenLine, HALFBAND_TEST_LENGTH, interpolatedBlock);
    sig_filter_halfbandFIR_decimate(stage->coefficients, numTaps, evenLine,
        oddLine, HALFBAND_TEST_LENGTH, decimatedBlock);

    // Process one sample at a time, starting each line one sample later.
    for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
        sig_filter_halfbandFIR_interpolate(stage->coefficients, numTaps,
            &evenLine[n], 1, &interpolatedSamples[2 * n]);
        sig_filter_halfbandFIR_decimate(stage->coefficients, numTaps,
            &evenLine[n], &oddLine[n], 1, &decimatedSamples[n]);
    }

    TEST_ASSERT_EQUAL_MEMORY(interpolatedBlock, interpolatedSamples,
        sizeof(interpolatedBlock));
    TEST_ASSERT_EQUAL_MEMORY(decimatedBlock, decimatedSamples,
        sizeof(decimatedBlock));
}

#define HALFBAND_TEST_MAX_COEFFICIENTS 6
#define HALFBAND_TEST_NUM_IIR_STAGES (2 * sig_OVERSAMPLING_MAX_STAGES)

// Returns one stage of the two IIR designs, which together have tables of
// 1 to 6 values.
const struct sig_filter_HalfbandStage* halfbandIIRTestStage(size_t i) {
    const struct sig_filter_OversamplingDesign* design = i <
        sig_OVERSAMPLING_MAX_STAGES ? &sig_oversampling_iir60 :
        &sig_oversampling_iir90;

    return &design->stages[i % sig_OVERSAMPLING_MAX_STAGES];
}

// Applies the allpass section (a + z^-2) / (1 + a * z^-2) to signal in place.
void applyHalfbandAllpassSection(double a, double* signal, size_t length) {
    double previousX[2] = {0.0, 0.0};
    double previousY[2] = {0.0, 0.0};

    for (size_t n = 0; n < length; n++) {
        double x = signal[n];
        double y = a * x + previousX[1] - a * previousY[1];
        previousX[1] = previousX[0];
        previousX[0] = x;
        previousY[1] = previousY[0];
        previousY[0] = y;
        signal[n] = y;
    }
}

double referenceHalfbandIIRDelayed[OVERSAMPLING_TEST_MAX_LENGTH];

// Applies the transfer function 0.5 * (A0(z^2) + z^-1 * A1(z^2)) to up to
// OVERSAMPLING_TEST_MAX_LENGTH samples. A0 and A1 are the cascades of allpass
// sections with even-indexed and odd-indexed coefficients.
void referenceHalfbandIIR(const struct sig_filter_HalfbandStage* stage,
    const double* in, size_t length, double* out) {
    double* delayed = referenceHalfbandIIRDelayed;

    for (size_t n = 0; n < length; n++) {
        out[n] = in[n];
        delayed[n] = n == 0 ? 0.0 : in[n - 1];
    }

    for (size_t i = 0; i < stage->numCoefficients; i++) {
        applyHalfbandAllpassSection((double) stage->coefficients[i],
            i % 2 == 0 ? out : delayed, length);
    }

    for (size_t n = 0; n < length; n++) {
        out[n] = 0.5 * (out[n] + delayed[n]);
    }
}

void test_sig_filter_halfbandIIR_interpolate_matchesTransferFunction(void) {
    for (size_t i = 0; i < HALFBAND_TEST_NUM_IIR_STAGES; i++) {
        const struct sig_filter_HalfbandStage* stage =
            halfbandIIRTestStage(i);
        float state[HALFBAND_TEST_MAX_COEFFICIENTS + 2];
        float in[HALFBAND_TEST_LENGTH];
        float actual[2 * HALFBAND_TEST_LENGTH];
        double zeroStuffed[2 * HALFBAND_TEST_LENGTH];
        double expected[2 * HALFBAND_TEST_LENGTH];
        sig_fillWithSilence(state, stage->numCoefficients + 2);
        fillWithNoise(in, HALFBAND_TEST_LENGTH, 5);
        for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
            zeroStuffed[2 * n] = (double) in[n];
            zeroStuffed[2 * n + 1] = 0.0;
        }
        referenceHalfbandIIR(stage, zeroStuffed, 2 * HALFBAND_TEST_LENGTH,
            expected);

        sig_filter_halfbandIIR_interpolate(stage->coefficients,
            stage->numCoefficients, state, in, HALFBAND_TEST_LENGTH, actual);

        for (size_t n = 0; n < 2 * HALFBAND_TEST_LENGTH; n++) {
            TEST_ASSERT_FLOAT_WITHIN(2e-6f, (float) (2.0 * expected[n]),
                actual[n]);
        }
    }
}

void test_sig_filter_halfbandIIR_decimate_matchesTransferFunction(void) {
    for (size_t i = 0; i < HALFBAND_TEST_NUM_IIR_STAGES; i++) {
        const struct sig_filter_HalfbandStage* stage =
            halfbandIIRTestStage(i);
        float state[HALFBAND_TEST_MAX_COEFFICIENTS + 3];
        float in[2 * HALFBAND_TEST_LENGTH];
        float actual[HALFBAND_TEST_LENGTH];
        double reference[2 * HALFBAND_TEST_LENGTH];
        double expected[2 * HALFBAND_TEST_LENGTH];
        sig_fillWithSilence(state, stage->numCoefficients + 3);
        fillWithNoise(in, 2 * HALFBAND_TEST_LENGTH, 6);
        for (size_t n = 0; n < 2 * HALFBAND_TEST_LENGTH; n++) {
            reference[n] = (double) in[n];
        }
        referenceHalfbandIIR(stage, reference, 2 * HALFBAND_TEST_LENGTH,
            expected);

        sig_filter_halfbandIIR_decimate(stage->coefficients,
            stage->numCoefficients, state, in, HALFBAND_TEST_LENGTH, actual);

        // The decimator keeps the filtered samples with even indices.
        for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
            TEST_ASSERT_FLOAT_WITHIN(2e-6f, (float) expected[2 * n],
                actual[n]);
        }
    }
}

void test_sig_filter_halfbandIIR_perSampleCalls(void) {
    const struct sig_filter_HalfbandStage* stage =
        &sig_oversampling_iir90.stages[1];
    size_t numCoefficients = stage->numCoefficients;
    float in[2 * HALFBAND_TEST_LENGTH];
    float interpolatedBlock[2 * HALFBAND_TEST_LENGTH];
    float interpolatedSamples[2 * HALFBAND_TEST_LENGTH];
    float decimatedBlock[HALFBAND_TEST_LENGTH];
    float decimatedSamples[HALFBAND_TEST_LENGTH];
    float blockState[HALFBAND_TEST_MAX_COEFFICIENTS + 3];
    float sampleState[HALFBAND_TEST_MAX_COEFFICIENTS + 3];
    fillWithNoise(in, 2 * HALFBAND_TEST_LENGTH, 7);

    sig_fillWithSilence(blockState, numCoefficients + 2);
    sig_fillWithSilence(sampleState, numCoefficients + 2);
    sig_filter_halfbandIIR_interpolate(stage->coefficients, numCoefficients,
        blockState, in, HALFBAND_TEST_LENGTH, interpolatedBlock);
    for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
        sig_filter_halfbandIIR_interpolate(stage->coefficients,
            numCoefficients, sampleState, &in[n], 1,
            &interpolatedSamples[2 * n]);
    }

    TEST_ASSERT_EQUAL_MEMORY(interpolatedBlock, interpolatedSamples,
        sizeof(interpolatedBlock));

    sig_fillWithSilence(blockState, numCoefficients + 3);
    sig_fillWithSilence(sampleState, numCoefficients + 3);
    sig_filter_halfbandIIR_decimate(stage->coefficients, numCoefficients,
        blockState, in, HALFBAND_TEST_LENGTH, decimatedBlock);
    for (size_t n = 0; n < HALFBAND_TEST_LENGTH; n++) {
        sig_filter_halfbandIIR_decimate(stage->coefficients, numCoefficients,
            sampleState, &in[2 * n], 1, &decimatedSamples[n]);
    }

    TEST_ASSERT_EQUAL_MEMORY(decimatedBlock, decimatedSamples,
        sizeof(decimatedBlock));
}

#define NUM_INVALID_OVERSAMPLING_FACTORS 7

const uint8_t invalidOversamplingFactors[NUM_INVALID_OVERSAMPLING_FACTORS] = {
    0, 3, 6, 10, 12, 14, 32
};

void test_sig_filter_OversamplingDesign_new_hasEmptyStages(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    struct sig_filter_OversamplingDesign* design =
        sig_filter_OversamplingDesign_new(&allocator, &status);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    for (size_t i = 0; i < sig_OVERSAMPLING_MAX_STAGES; i++) {
        TEST_ASSERT_NULL(design->stages[i].coefficients);
        TEST_ASSERT_EQUAL_size_t(0, design->stages[i].numCoefficients);
    }

    sig_filter_OversamplingDesign_destroy(&allocator, design);
}

void test_sig_filter_Upsampler_new_rejectsInvalidArguments(void) {
    struct sig_Status status;

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_filter_Upsampler_new(&allocator, NULL, 4, 48,
        &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    for (size_t i = 0; i < NUM_INVALID_OVERSAMPLING_FACTORS; i++) {
        sig_Status_init(&status);
        TEST_ASSERT_NULL(sig_filter_Upsampler_new(&allocator,
            &sig_oversampling_fir60, invalidOversamplingFactors[i], 48,
            &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    }

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_filter_Upsampler_new(&allocator,
        &sig_oversampling_fir60, 4, 0, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
}

// The state of a counting allocator, which counts requests and can refuse them.
size_t countingAllocator_numRequests = 0;
size_t countingAllocator_numAllocations = 0;
size_t countingAllocator_numFrees = 0;
// The sum of the sizes of every request.
size_t countingAllocator_numBytes = 0;
// Which request to refuse, counting from 1, or 0 for none.
size_t countingAllocator_failingRequest = 0;

void* countingAllocator_malloc(struct sig_Allocator* allocator, size_t size) {
    if (size == 0) {
        return NULL;
    }

    countingAllocator_numRequests++;
    countingAllocator_numBytes += size;
    if (countingAllocator_numRequests == countingAllocator_failingRequest) {
        return NULL;
    }

    countingAllocator_numAllocations++;

    return sig_TLSFAllocator_malloc(allocator, size);
}

void countingAllocator_free(struct sig_Allocator* allocator, void* obj) {
    if (obj == NULL) {
        return;
    }

    countingAllocator_numFrees++;
    sig_TLSFAllocator_free(allocator, obj);
}

struct sig_AllocatorImpl countingAllocatorImpl = {
    .init = sig_TLSFAllocator_init,
    .malloc = countingAllocator_malloc,
    .free = countingAllocator_free
};

// Allocates from the heap initialized in setUp().
struct sig_Allocator countingAllocator = {
    .impl = &countingAllocatorImpl,
    .heap = &heap
};

void countingAllocator_reset(size_t failingRequest) {
    countingAllocator_numRequests = 0;
    countingAllocator_numAllocations = 0;
    countingAllocator_numFrees = 0;
    countingAllocator_numBytes = 0;
    countingAllocator_failingRequest = failingRequest;
}

typedef void* (*OversamplingConstructor)(struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status);

typedef void (*OversamplingDestructor)(struct sig_Allocator* allocator,
    void* object);

void* newUpsampler(struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    return sig_filter_Upsampler_new(allocator, design, factor, maxBlockSize,
        status);
}

void destroyUpsampler(struct sig_Allocator* allocator, void* object) {
    sig_filter_Upsampler_destroy(allocator, (
        struct sig_filter_Upsampler*) object);
}

// Refuses each of a constructor's allocations in turn, then lets it succeed.
void testAssertConstructorReportsFailedAllocations(
    OversamplingConstructor construct, OversamplingDestructor destroy,
    const struct sig_filter_OversamplingDesign* design) {
    struct sig_Status status;
    void* object = NULL;
    size_t failingRequest = 0;

    while (object == NULL) {
        failingRequest++;
        TEST_ASSERT_LESS_THAN_size_t(64, failingRequest);
        countingAllocator_reset(failingRequest);
        sig_Status_init(&status);
        object = construct(&countingAllocator, design, 16, 48, &status);

        if (object == NULL) {
            TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
            TEST_ASSERT_EQUAL_size_t(countingAllocator_numAllocations,
                countingAllocator_numFrees);
        }
    }

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_GREATER_THAN_size_t(1, countingAllocator_numAllocations);
    TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numFrees);

    destroy(&countingAllocator, object);

    TEST_ASSERT_EQUAL_size_t(countingAllocator_numAllocations,
        countingAllocator_numFrees);
}

void test_sig_filter_Upsampler_new_reportsFailedAllocation(void) {
    testAssertConstructorReportsFailedAllocations(newUpsampler,
        destroyUpsampler, &sig_oversampling_fir90);
    testAssertConstructorReportsFailedAllocations(newUpsampler,
        destroyUpsampler, &sig_oversampling_iir90);
}

void test_sig_filter_Downsampler_new_rejectsInvalidArguments(void) {
    struct sig_Status status;

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_filter_Downsampler_new(&allocator, NULL, 4, 48,
        &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    for (size_t i = 0; i < NUM_INVALID_OVERSAMPLING_FACTORS; i++) {
        sig_Status_init(&status);
        TEST_ASSERT_NULL(sig_filter_Downsampler_new(&allocator,
            &sig_oversampling_fir60, invalidOversamplingFactors[i], 48,
            &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    }

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_filter_Downsampler_new(&allocator,
        &sig_oversampling_fir60, 4, 0, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
}

void* newDownsampler(struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    return sig_filter_Downsampler_new(allocator, design, factor, maxBlockSize,
        status);
}

void destroyDownsampler(struct sig_Allocator* allocator, void* object) {
    sig_filter_Downsampler_destroy(allocator, (
        struct sig_filter_Downsampler*) object);
}

void test_sig_filter_Downsampler_new_reportsFailedAllocation(void) {
    testAssertConstructorReportsFailedAllocations(newDownsampler,
        destroyDownsampler, &sig_oversampling_fir90);
    testAssertConstructorReportsFailedAllocations(newDownsampler,
        destroyDownsampler, &sig_oversampling_iir90);
}

void test_sig_filter_Oversampler_new_rejectsInvalidArguments(void) {
    struct sig_Status status;

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_filter_Oversampler_new(&allocator, NULL, 4, 48,
        &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    for (size_t i = 0; i < NUM_INVALID_OVERSAMPLING_FACTORS; i++) {
        sig_Status_init(&status);
        TEST_ASSERT_NULL(sig_filter_Oversampler_new(&allocator,
            &sig_oversampling_fir60, invalidOversamplingFactors[i], 48,
            &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    }

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_filter_Oversampler_new(&allocator,
        &sig_oversampling_fir60, 4, 0, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
}

void* newOversampler(struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    return sig_filter_Oversampler_new(allocator, design, factor, maxBlockSize,
        status);
}

void destroyOversampler(struct sig_Allocator* allocator, void* object) {
    sig_filter_Oversampler_destroy(allocator, (
        struct sig_filter_Oversampler*) object);
}

void test_sig_filter_Oversampler_new_reportsFailedAllocation(void) {
    testAssertConstructorReportsFailedAllocations(newOversampler,
        destroyOversampler, &sig_oversampling_fir90);
    testAssertConstructorReportsFailedAllocations(newOversampler,
        destroyOversampler, &sig_oversampling_iir90);
}

// The delay applied by a design's upsampler to the input of its last
// stage at 2x, 4x, 8x, and 16x.
const size_t expectedLastStageDelays[NUM_OVERSAMPLING_DESIGNS][
    sig_OVERSAMPLING_MAX_STAGES] = {
    {0, 1, 3, 3},
    {0, 1, 1, 7},
    {0, 0, 0, 0},
    {0, 0, 0, 0}
};

double referenceBlocks[3][OVERSAMPLING_TEST_MAX_LENGTH];
float oversamplingTestInput[OVERSAMPLING_TEST_MAX_LENGTH];
float oversamplingTestOutput[OVERSAMPLING_TEST_MAX_LENGTH];
double oversamplingTestExpected[OVERSAMPLING_TEST_MAX_LENGTH];

// Delays a signal in place by a number of samples.
void delaySignal(double* signal, size_t length, size_t delay) {
    for (size_t n = length; n > 0; n--) {
        signal[n - 1] = n > delay ? signal[n - 1 - delay] : 0.0;
    }
}

// Calculates an upsampler's expected output without using the library's
// filters. Inserts zeros and filters at the higher rate, in double precision.
void referenceUpsample(const struct sig_filter_OversamplingDesign* design,
    size_t numStages, size_t lastStageDelay, const float* in, size_t length,
    double* out) {
    double* current = referenceBlocks[0];
    double* next = referenceBlocks[1];
    double* zeroStuffed = referenceBlocks[2];

    for (size_t n = 0; n < length; n++) {
        current[n] = (double) in[n];
    }

    for (size_t i = 0; i < numStages; i++) {
        const struct sig_filter_HalfbandStage* stage = &design->stages[i];

        if (design->type == SIG_FILTER_HALFBAND_FIR) {
            if (i == numStages - 1) {
                delaySignal(current, length, lastStageDelay);
            }
            referenceHalfbandFIRInterpolate(stage, current, length, next);
        } else {
            for (size_t n = 0; n < length; n++) {
                zeroStuffed[2 * n] = current[n];
                zeroStuffed[2 * n + 1] = 0.0;
            }
            referenceHalfbandIIR(stage, zeroStuffed, 2 * length, next);
            for (size_t n = 0; n < 2 * length; n++) {
                next[n] *= 2.0;
            }
        }

        double* swap = current;
        current = next;
        next = swap;
        length *= 2;
    }

    for (size_t n = 0; n < length; n++) {
        out[n] = current[n];
    }
}

void test_sig_filter_Upsampler_generate_matchesReference(void) {
    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            const size_t outputLength = OVERSAMPLING_TEST_LENGTH << numStages;
            struct sig_Status status;
            sig_Status_init(&status);
            struct sig_filter_Upsampler* upsampler = sig_filter_Upsampler_new(
                &allocator, oversamplingDesigns[i], (uint8_t) (1 << numStages),
                OVERSAMPLING_TEST_LENGTH, &status);
            fillWithNoise(oversamplingTestInput, OVERSAMPLING_TEST_LENGTH,
                8);
            referenceUpsample(oversamplingDesigns[i], numStages,
                expectedLastStageDelays[i][numStages - 1],
                oversamplingTestInput, OVERSAMPLING_TEST_LENGTH,
                oversamplingTestExpected);

            sig_Status_init(&status);
            sig_filter_Upsampler_generate(upsampler, oversamplingTestInput,
                OVERSAMPLING_TEST_LENGTH, oversamplingTestOutput, &status);

            TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
            for (size_t n = 0; n < outputLength; n++) {
                TEST_ASSERT_FLOAT_WITHIN_MESSAGE(2e-6f,
                    (float) oversamplingTestExpected[n],
                    oversamplingTestOutput[n],
                    oversamplingCaseMessage(i, numStages, "sample", n));
            }

            sig_filter_Upsampler_destroy(&allocator, upsampler);
        }
    }
}

// Calculates a downsampler's expected output without using the library's
// filters. Filters at the higher rate in double precision, and discards every
// second sample.
void referenceDownsample(const struct sig_filter_OversamplingDesign* design,
    size_t numStages, const float* in, size_t length, double* out) {
    double* current = referenceBlocks[0];
    double* next = referenceBlocks[1];
    double* filtered = referenceBlocks[2];

    for (size_t n = 0; n < length << numStages; n++) {
        current[n] = (double) in[n];
    }

    for (size_t i = numStages; i > 0; i--) {
        const struct sig_filter_HalfbandStage* stage = &design->stages[i - 1];
        const size_t stageLength = length << (i - 1);

        if (design->type == SIG_FILTER_HALFBAND_FIR) {
            referenceHalfbandFIRDecimate(stage, current, stageLength, next);
        } else {
            referenceHalfbandIIR(stage, current, 2 * stageLength, filtered);
            for (size_t n = 0; n < stageLength; n++) {
                next[n] = filtered[2 * n];
            }
        }

        double* swap = current;
        current = next;
        next = swap;
    }

    for (size_t n = 0; n < length; n++) {
        out[n] = current[n];
    }
}

void test_sig_filter_Downsampler_generate_matchesReference(void) {
    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            const size_t inputLength = OVERSAMPLING_TEST_LENGTH << numStages;
            struct sig_Status status;
            sig_Status_init(&status);
            struct sig_filter_Downsampler* downsampler =
                sig_filter_Downsampler_new(&allocator, oversamplingDesigns[i],
                    (uint8_t) (1 << numStages), OVERSAMPLING_TEST_LENGTH,
                    &status);
            fillWithNoise(oversamplingTestInput, inputLength, 9);
            referenceDownsample(oversamplingDesigns[i], numStages,
                oversamplingTestInput, OVERSAMPLING_TEST_LENGTH,
                oversamplingTestExpected);

            sig_Status_init(&status);
            sig_filter_Downsampler_generate(downsampler, oversamplingTestInput,
                OVERSAMPLING_TEST_LENGTH, oversamplingTestOutput, &status);

            TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
            for (size_t n = 0; n < OVERSAMPLING_TEST_LENGTH; n++) {
                TEST_ASSERT_FLOAT_WITHIN_MESSAGE(2e-6f,
                    (float) oversamplingTestExpected[n],
                    oversamplingTestOutput[n],
                    oversamplingCaseMessage(i, numStages, "sample", n));
            }

            sig_filter_Downsampler_destroy(&allocator, downsampler);
        }
    }
}

#define NUM_CALL_LENGTHS 5
#define NUM_CALL_LENGTH_CASES (NUM_CALL_LENGTHS + 1)
#define CALL_LENGTH_MAX_BLOCK_SIZE 128

const size_t callLengths[NUM_CALL_LENGTHS] = {1, 2, 7, 48, 128};

size_t callLengthForCase(size_t caseIdx, size_t callIdx, size_t remaining) {
    const size_t length = callLengths[caseIdx < NUM_CALL_LENGTHS ? caseIdx :
        callIdx % NUM_CALL_LENGTHS];

    return remaining < length ? remaining : length;
}

float oversamplingTestChunkedOutput[OVERSAMPLING_TEST_MAX_LENGTH];

void test_sig_filter_Upsampler_generate_callLengths(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    fillWithNoise(oversamplingTestInput, OVERSAMPLING_TEST_LENGTH, 10);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            const uint8_t factor = (uint8_t) (1 << numStages);
            struct sig_filter_Upsampler* upsampler = sig_filter_Upsampler_new(
                &allocator, oversamplingDesigns[i], factor,
                OVERSAMPLING_TEST_LENGTH, &status);
            sig_filter_Upsampler_generate(upsampler, oversamplingTestInput,
                OVERSAMPLING_TEST_LENGTH, oversamplingTestOutput, &status);
            sig_filter_Upsampler_destroy(&allocator, upsampler);

            for (size_t j = 0; j < NUM_CALL_LENGTH_CASES; j++) {
                size_t n = 0;
                upsampler = sig_filter_Upsampler_new(&allocator,
                    oversamplingDesigns[i], factor,
                    CALL_LENGTH_MAX_BLOCK_SIZE, &status);
                for (size_t callIdx = 0; n < OVERSAMPLING_TEST_LENGTH;
                    callIdx++) {
                    const size_t length = callLengthForCase(j, callIdx,
                        OVERSAMPLING_TEST_LENGTH - n);
                    sig_filter_Upsampler_generate(upsampler,
                        &oversamplingTestInput[n], length,
                        &oversamplingTestChunkedOutput[n * factor], &status);
                    n += length;
                }
                sig_filter_Upsampler_destroy(&allocator, upsampler);

                TEST_ASSERT_EQUAL_MEMORY_MESSAGE(oversamplingTestOutput,
                    oversamplingTestChunkedOutput,
                    OVERSAMPLING_TEST_LENGTH * factor * sizeof(float),
                    oversamplingCaseMessage(i, numStages,
                        "call length case", j));
            }
        }
    }
}

void test_sig_filter_Downsampler_generate_callLengths(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    fillWithNoise(oversamplingTestInput, OVERSAMPLING_TEST_MAX_LENGTH, 11);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            const uint8_t factor = (uint8_t) (1 << numStages);
            struct sig_filter_Downsampler* downsampler =
                sig_filter_Downsampler_new(&allocator, oversamplingDesigns[i],
                    factor, OVERSAMPLING_TEST_LENGTH, &status);
            sig_filter_Downsampler_generate(downsampler, oversamplingTestInput,
                OVERSAMPLING_TEST_LENGTH, oversamplingTestOutput, &status);
            sig_filter_Downsampler_destroy(&allocator, downsampler);

            for (size_t j = 0; j < NUM_CALL_LENGTH_CASES; j++) {
                size_t n = 0;
                downsampler = sig_filter_Downsampler_new(&allocator,
                    oversamplingDesigns[i], factor,
                    CALL_LENGTH_MAX_BLOCK_SIZE, &status);
                for (size_t callIdx = 0; n < OVERSAMPLING_TEST_LENGTH;
                    callIdx++) {
                    const size_t length = callLengthForCase(j, callIdx,
                        OVERSAMPLING_TEST_LENGTH - n);
                    sig_filter_Downsampler_generate(downsampler,
                        &oversamplingTestInput[n * factor], length,
                        &oversamplingTestChunkedOutput[n], &status);
                    n += length;
                }
                sig_filter_Downsampler_destroy(&allocator, downsampler);

                TEST_ASSERT_EQUAL_MEMORY_MESSAGE(oversamplingTestOutput,
                    oversamplingTestChunkedOutput,
                    OVERSAMPLING_TEST_LENGTH * sizeof(float),
                    oversamplingCaseMessage(i, numStages,
                        "call length case", j));
            }
        }
    }
}

void test_sig_filter_Upsampler_generate_doesNotAllocate(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    fillWithNoise(oversamplingTestInput, 48, 12);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        countingAllocator_reset(0);
        struct sig_filter_Upsampler* upsampler = sig_filter_Upsampler_new(
            &countingAllocator, oversamplingDesigns[i], 16, 48, &status);
        TEST_ASSERT_NOT_NULL(upsampler);
        countingAllocator_reset(0);

        for (size_t j = 0; j < 100; j++) {
            sig_filter_Upsampler_generate(upsampler, oversamplingTestInput, 48,
                oversamplingTestOutput, &status);
        }

        TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numRequests);
        TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numFrees);
        sig_filter_Upsampler_destroy(&countingAllocator, upsampler);
    }
}

void test_sig_filter_Downsampler_generate_doesNotAllocate(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    fillWithNoise(oversamplingTestInput, 16 * 48, 13);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        countingAllocator_reset(0);
        struct sig_filter_Downsampler* downsampler = sig_filter_Downsampler_new(
            &countingAllocator, oversamplingDesigns[i], 16, 48, &status);
        TEST_ASSERT_NOT_NULL(downsampler);
        countingAllocator_reset(0);

        for (size_t j = 0; j < 100; j++) {
            sig_filter_Downsampler_generate(downsampler, oversamplingTestInput,
                48, oversamplingTestOutput, &status);
        }

        TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numRequests);
        TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numFrees);
        sig_filter_Downsampler_destroy(&countingAllocator, downsampler);
    }
}

void test_sig_filter_Upsampler_generate_exceedsCapacity(void) {
    struct sig_Status status;
    fillWithNoise(oversamplingTestInput, 49, 14);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        sig_Status_init(&status);
        struct sig_filter_Upsampler* upsampler = sig_filter_Upsampler_new(
            &allocator, oversamplingDesigns[i], 4, 48, &status);
        sig_fillWithValue(oversamplingTestOutput, 4 * 49, 123.0f);

        sig_Status_init(&status);
        sig_filter_Upsampler_generate(upsampler, oversamplingTestInput, 49,
            oversamplingTestOutput, &status);

        TEST_ASSERT_EQUAL(SIG_ERROR_EXCEEDS_CAPACITY, status.result);
        for (size_t n = 0; n < 4 * 49; n++) {
            TEST_ASSERT_EQUAL_FLOAT(123.0f, oversamplingTestOutput[n]);
        }

        sig_filter_Upsampler_destroy(&allocator, upsampler);
    }
}

void test_sig_filter_Downsampler_generate_exceedsCapacity(void) {
    struct sig_Status status;
    fillWithNoise(oversamplingTestInput, 4 * 49, 15);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        sig_Status_init(&status);
        struct sig_filter_Downsampler* downsampler = sig_filter_Downsampler_new(
            &allocator, oversamplingDesigns[i], 4, 48, &status);
        sig_fillWithValue(oversamplingTestOutput, 49, 123.0f);

        sig_Status_init(&status);
        sig_filter_Downsampler_generate(downsampler, oversamplingTestInput, 49,
            oversamplingTestOutput, &status);

        TEST_ASSERT_EQUAL(SIG_ERROR_EXCEEDS_CAPACITY, status.result);
        for (size_t n = 0; n < 49; n++) {
            TEST_ASSERT_EQUAL_FLOAT(123.0f, oversamplingTestOutput[n]);
        }

        sig_filter_Downsampler_destroy(&allocator, downsampler);
    }
}

void test_sig_filter_Oversampler_init_resetsState(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    float* noise = oversamplingTestInput;
    float* signal = &oversamplingTestInput[OVERSAMPLING_TEST_LENGTH];
    float* expected = oversamplingTestOutput;
    float* actual = oversamplingTestChunkedOutput;
    fillWithNoise(noise, OVERSAMPLING_TEST_LENGTH, 16);
    fillWithNoise(signal, OVERSAMPLING_TEST_LENGTH, 17);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            const uint8_t factor = (uint8_t) (1 << numStages);
            struct sig_filter_Oversampler* freshOversampler =
                sig_filter_Oversampler_new(&allocator, oversamplingDesigns[i],
                    factor, 48, &status);
            struct sig_filter_Oversampler* usedOversampler =
                sig_filter_Oversampler_new(&allocator, oversamplingDesigns[i],
                    factor, 48, &status);
            oversampleSignal(freshOversampler, signal,
                OVERSAMPLING_TEST_LENGTH, 48, NULL, expected);
            oversampleSignal(usedOversampler, noise,
                OVERSAMPLING_TEST_LENGTH, 7, NULL, actual);

            sig_filter_Oversampler_init(usedOversampler);
            oversampleSignal(usedOversampler, signal,
                OVERSAMPLING_TEST_LENGTH, 48, NULL, actual);

            TEST_ASSERT_EQUAL_MEMORY_MESSAGE(expected, actual,
                OVERSAMPLING_TEST_LENGTH * sizeof(float),
                oversamplingCaseMessage(i, numStages, "block size", 48));
            sig_filter_Oversampler_destroy(&allocator, freshOversampler);
            sig_filter_Oversampler_destroy(&allocator, usedOversampler);
        }
    }
}

#define SILENCE_TEST_NOISE_LENGTH 48000
#define SILENCE_TEST_SILENCE_LENGTH 4096
#define SILENCE_TEST_LENGTH (SILENCE_TEST_NOISE_LENGTH + \
    SILENCE_TEST_SILENCE_LENGTH)

float silenceTestInput[SILENCE_TEST_LENGTH];
float silenceTestOutput[SILENCE_TEST_LENGTH];

#define NUM_SILENCE_TEST_BLOCK_SIZES 6

const size_t silenceTestBlockSizes[NUM_SILENCE_TEST_BLOCK_SIZES] = {
    1, 48, 63, 64, 512, 4096
};

size_t countSubnormalSamples(const float* buffer, size_t length) {
    size_t count = 0;

    for (size_t n = 0; n < length; n++) {
        if (fpclassify(buffer[n]) == FP_SUBNORMAL) {
            count++;
        }
    }

    return count;
}

void test_sig_filter_Oversampler_iirSilenceReachesZero(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    fillWithNoise(silenceTestInput, SILENCE_TEST_NOISE_LENGTH, 18);
    sig_fillWithSilence(&silenceTestInput[SILENCE_TEST_NOISE_LENGTH],
        SILENCE_TEST_SILENCE_LENGTH);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        if (oversamplingDesigns[i]->type != SIG_FILTER_HALFBAND_IIR) {
            continue;
        }

        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            for (size_t j = 0; j < NUM_SILENCE_TEST_BLOCK_SIZES; j++) {
                const size_t blockSize = silenceTestBlockSizes[j];
                struct sig_filter_Oversampler* oversampler =
                    sig_filter_Oversampler_new(&allocator,
                        oversamplingDesigns[i], (uint8_t) (1 << numStages),
                        blockSize, &status);

                oversampleSignal(oversampler, silenceTestInput,
                    SILENCE_TEST_LENGTH, blockSize, NULL, silenceTestOutput);

                // The noise reaches the output.
                TEST_ASSERT_TRUE(silenceTestOutput[
                    SILENCE_TEST_NOISE_LENGTH - 1] != 0.0f);
                TEST_ASSERT_EQUAL_size_t_MESSAGE(0,
                    countSubnormalSamples(silenceTestOutput,
                        SILENCE_TEST_LENGTH),
                    oversamplingCaseMessage(i, numStages,
                        "subnormal samples at block size", blockSize));
                for (size_t n = SILENCE_TEST_NOISE_LENGTH + 1024;
                    n < SILENCE_TEST_LENGTH; n++) {
                    TEST_ASSERT_TRUE_MESSAGE(silenceTestOutput[n] == 0.0f,
                        oversamplingCaseMessage(i, numStages, "sample", n));
                }

                sig_filter_Oversampler_destroy(&allocator, oversampler);
            }
        }
    }
}

void test_dftBinMagnitude_knownSine(void) {
    // A sine of amplitude a on bin k of an N-sample window has a magnitude
    // of a * N / 2 at bin k, and of zero at every other bin up to N / 2.
    float signal[1024];
    for (size_t n = 0; n < 1024; n++) {
        signal[n] = (float) (0.5 * sin(2.0 * OVERSAMPLING_TEST_PI * 107.0 *
            (double) n / 1024.0));
    }

    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f,
        (float) (dftBinMagnitude(signal, 1024, 107) / 512.0));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f,
        (float) (dftBinMagnitude(signal, 1024, 108) / 512.0));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f,
        (float) (dftBinMagnitude(signal, 1024, 0) / 512.0));
}

#define MEASUREMENT_MAX_LENGTH (16 * MEASUREMENT_LENGTH)

float measurementInput[MEASUREMENT_MAX_LENGTH];
float measurementOutput[MEASUREMENT_MAX_LENGTH];

void test_sig_filter_Oversampler_passbandRipple(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            struct sig_filter_Oversampler* oversampler =
                sig_filter_Oversampler_new(&allocator, oversamplingDesigns[i],
                    (uint8_t) (1 << numStages), MEASUREMENT_BLOCK_SIZE,
                    &status);

            for (size_t j = 0; j < NUM_PASSBAND_BINS; j++) {
                double gain = measureRoundTripGain(oversampler,
                    passbandBins[j], measurementInput, measurementOutput);

                TEST_ASSERT_TRUE_MESSAGE(
                    fabs(gain) <= passbandRippleLimits[i],
                    oversamplingMeasurementMessage(i, numStages,
                        "round-trip gain in dB", gain));
            }

            sig_filter_Oversampler_destroy(&allocator, oversampler);
        }
    }
}

#define NUM_REJECTION_BINS 4

const size_t rejectionBins[NUM_REJECTION_BINS] = {107, 211, 331, 419};

void test_sig_filter_Upsampler_imageRejection(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            struct sig_filter_Upsampler* upsampler = sig_filter_Upsampler_new(
                &allocator, oversamplingDesigns[i], (uint8_t) (1 << numStages),
                MEASUREMENT_BLOCK_SIZE, &status);

            for (size_t j = 0; j < NUM_REJECTION_BINS; j++) {
                double image = measureWorstImage(upsampler, rejectionBins[j],
                    measurementInput, measurementOutput);

                TEST_ASSERT_TRUE_MESSAGE(image <= rejectionLimits[i],
                    oversamplingMeasurementMessage(i, numStages,
                        "worst image in dB", image));
            }

            sig_filter_Upsampler_destroy(&allocator, upsampler);
        }
    }
}

void test_sig_filter_Downsampler_aliasRejection(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            struct sig_filter_Downsampler* downsampler =
                sig_filter_Downsampler_new(&allocator, oversamplingDesigns[i],
                    (uint8_t) (1 << numStages), MEASUREMENT_BLOCK_SIZE,
                    &status);

            for (size_t j = 0; j < NUM_REJECTION_BINS; j++) {
                double alias = measureWorstAlias(downsampler,
                    rejectionBins[j], measurementInput, measurementOutput);

                TEST_ASSERT_TRUE_MESSAGE(alias <= rejectionLimits[i],
                    oversamplingMeasurementMessage(i, numStages,
                        "worst alias in dB", alias));
            }

            sig_filter_Downsampler_destroy(&allocator, downsampler);
        }
    }
}

void test_sig_filter_Oversampler_latency(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            struct sig_filter_Oversampler* oversampler =
                sig_filter_Oversampler_new(&allocator, oversamplingDesigns[i],
                    (uint8_t) (1 << numStages), MEASUREMENT_BLOCK_SIZE,
                    &status);

            double centroid = measureLatency(oversampler, measurementInput,
                measurementOutput);
            double upsamplerCentroid = measureUpsamplerLatency(
                oversampler->upsampler, measurementInput, measurementOutput);
            double downsamplerCentroid = measureDownsamplerLatency(
                oversampler->downsampler, measurementInput,
                measurementOutput);

            if (oversamplingDesigns[i]->type == SIG_FILTER_HALFBAND_FIR) {
                TEST_ASSERT_EQUAL_FLOAT_MESSAGE(
                    firLatencies[i][numStages - 1], oversampler->latency,
                    oversamplingCaseMessage(i, numStages, "stages",
                        numStages));
            }
            TEST_ASSERT_TRUE_MESSAGE(
                fabs(centroid - (double) oversampler->latency) <= 0.001,
                oversamplingMeasurementMessage(i, numStages,
                    "centroid of the impulse response", centroid));
            TEST_ASSERT_TRUE_MESSAGE(fabs(upsamplerCentroid -
                (double) oversampler->upsampler->latency) <= 0.001,
                oversamplingMeasurementMessage(i, numStages,
                    "centroid of the upsampler's impulse response",
                    upsamplerCentroid));
            TEST_ASSERT_TRUE_MESSAGE(fabs(downsamplerCentroid -
                (double) oversampler->downsampler->latency) <= 0.001,
                oversamplingMeasurementMessage(i, numStages,
                    "centroid of the downsampler's impulse response",
                    downsamplerCentroid));

            sig_filter_Oversampler_destroy(&allocator, oversampler);
        }
    }
}

void test_sig_filter_Oversampler_aliasSweep(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            struct sig_filter_Oversampler* oversampler =
                sig_filter_Oversampler_new(&allocator, oversamplingDesigns[i],
                    (uint8_t) (1 << numStages), MEASUREMENT_BLOCK_SIZE,
                    &status);

            double alias = measureAliasSweep(oversampler, saturateBlock,
                measurementInput, measurementOutput);

            TEST_ASSERT_TRUE_MESSAGE(
                alias <= saturationAliasLimit(i, numStages),
                oversamplingMeasurementMessage(i, numStages,
                    "worst alias in dB", alias));

            sig_filter_Oversampler_destroy(&allocator, oversampler);
        }
    }
}

void test_sig_dsp_SoftClip_matchesSoftClipFunction(void) {
    const size_t blockSize = audioSettings->blockSize;
    float* in = oversamplingTestInput;
    float* expected = oversamplingTestOutput;
    float* actual = oversamplingTestChunkedOutput;
    struct sig_dsp_SoftClip* softClip = sig_dsp_SoftClip_new(&allocator,
        context, NULL);
    softClip->parameters.threshold = 0.5f;
    fillWithNoise(in, 4 * blockSize, 19);
    for (size_t n = 0; n < 4 * blockSize; n++) {
        in[n] *= 2.0f;
        expected[n] = sig_shape_softClip(in[n], 0.5f);
    }

    for (size_t n = 0; n < 4 * blockSize; n += blockSize) {
        softClip->inputs.source = &in[n];
        softClip->signal.generate(softClip);
        for (size_t i = 0; i < blockSize; i++) {
            actual[n + i] = FLOAT_ARRAY(softClip->outputs.main)[i];
        }
    }

    TEST_ASSERT_EQUAL_MEMORY(expected, actual,
        4 * blockSize * sizeof(float));
    sig_dsp_SoftClip_destroy(&allocator, softClip);
}

struct sig_AudioSettings* measurementAudioSettings;
struct sig_SignalContext* measurementContext;

// Creates a signal context whose block size is MEASUREMENT_BLOCK_SIZE.
void newMeasurementContext(void) {
    measurementAudioSettings = sig_AudioSettings_new(&allocator, NULL);
    measurementAudioSettings->blockSize = MEASUREMENT_BLOCK_SIZE;
    measurementContext = sig_SignalContext_new(&allocator,
        measurementAudioSettings, NULL);
}

void destroyMeasurementContext(void) {
    sig_SignalContext_destroy(&allocator, measurementContext);
    sig_AudioSettings_destroy(&allocator, measurementAudioSettings);
}

void processWithSoftClip(void* signal, const float* in, size_t length,
    float* out) {
    struct sig_dsp_SoftClip* softClip = (struct sig_dsp_SoftClip*) signal;
    const size_t blockSize = softClip->signal.audioSettings->blockSize;

    if (softClip->oversampler != NULL) {
        sig_filter_Oversampler_init(softClip->oversampler);
    }

    for (size_t n = 0; n < length; n += blockSize) {
        softClip->inputs.source = (float*) &in[n];
        softClip->signal.generate(softClip);
        for (size_t i = 0; i < blockSize; i++) {
            out[n + i] = FLOAT_ARRAY(softClip->outputs.main)[i];
        }
    }
}

double softClipAliasLimit(size_t designIdx, size_t numStages) {
    const double limits[sig_OVERSAMPLING_MAX_STAGES - 1] = {
        -26.0, -39.0, -62.0
    };

    if (numStages < sig_OVERSAMPLING_MAX_STAGES) {
        return limits[numStages - 1];
    }

    return rejectionLimits[designIdx] == -60.0 ? -70.0 : -97.0;
}

void test_sig_dsp_SoftClip_newOversampled_aliasSweep(void) {
    struct sig_Status status;
    newMeasurementContext();

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            sig_Status_init(&status);
            struct sig_dsp_SoftClip* softClip =
                sig_dsp_SoftClip_newOversampled(&allocator,
                    measurementContext, oversamplingDesigns[i],
                    (uint8_t) (1 << numStages), &status);
            TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
            softClip->parameters.threshold = 0.5f;

            double alias = measureProcessorAliasSweep(processWithSoftClip,
                softClip, 2.0f, measurementInput, measurementOutput);

            TEST_ASSERT_TRUE_MESSAGE(alias <= softClipAliasLimit(i, numStages),
                oversamplingMeasurementMessage(i, numStages,
                    "worst alias in dB", alias));

            sig_dsp_SoftClip_destroy(&allocator, softClip);
        }
    }

    destroyMeasurementContext();
}

#define NUM_SOFT_CLIP_THRESHOLDS 2

const float softClipThresholds[NUM_SOFT_CLIP_THRESHOLDS] = {0.5f, 0.25f};

// The threshold applied by softClipBlock.
float softClipBlockThreshold = 0.5f;

void softClipBlock(float* block, size_t length) {
    for (size_t i = 0; i < length; i++) {
        block[i] = sig_shape_softClip(block[i], softClipBlockThreshold);
    }
}

void test_sig_dsp_SoftClip_newOversampled_matchesOversampler(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    float* in = measurementInput;
    float* expected = measurementOutput;
    float* actual = &measurementOutput[MEASUREMENT_LENGTH];
    newMeasurementContext();
    fillWithNoise(in, MEASUREMENT_LENGTH, 20);
    for (size_t n = 0; n < MEASUREMENT_LENGTH; n++) {
        in[n] *= 2.0f;
    }

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            const uint8_t factor = (uint8_t) (1 << numStages);
            struct sig_filter_Oversampler* oversampler =
                sig_filter_Oversampler_new(&allocator, oversamplingDesigns[i],
                    factor, MEASUREMENT_BLOCK_SIZE, &status);
            struct sig_dsp_SoftClip* softClip =
                sig_dsp_SoftClip_newOversampled(&allocator,
                    measurementContext, oversamplingDesigns[i], factor,
                    &status);

            for (size_t j = 0; j < NUM_SOFT_CLIP_THRESHOLDS; j++) {
                softClipBlockThreshold = softClipThresholds[j];
                sig_filter_Oversampler_init(oversampler);
                oversampleSignal(oversampler, in, MEASUREMENT_LENGTH,
                    MEASUREMENT_BLOCK_SIZE, softClipBlock, expected);

                softClip->parameters.threshold = softClipThresholds[j];
                processWithSoftClip(softClip, in, MEASUREMENT_LENGTH, actual);

                TEST_ASSERT_EQUAL_MEMORY_MESSAGE(expected, actual,
                    MEASUREMENT_LENGTH * sizeof(float),
                    oversamplingMeasurementMessage(i, numStages, "threshold",
                        (double) softClipThresholds[j]));
            }

            sig_dsp_SoftClip_destroy(&allocator, softClip);
            sig_filter_Oversampler_destroy(&allocator, oversampler);
        }
    }

    destroyMeasurementContext();
}

void test_sig_SignalContext_newOversampled_scalesAudioSettings(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    struct sig_SignalContext* oversampledContext =
        sig_SignalContext_newOversampled(&allocator, context, 4, &status);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_NOT_NULL(oversampledContext);
    TEST_ASSERT_EQUAL_FLOAT(4.0f * audioSettings->sampleRate,
        oversampledContext->audioSettings->sampleRate);
    TEST_ASSERT_EQUAL_size_t(4 * audioSettings->blockSize,
        oversampledContext->audioSettings->blockSize);
    TEST_ASSERT_EQUAL_size_t(audioSettings->numChannels,
        oversampledContext->audioSettings->numChannels);
    // The silence and unity signals should use the oversampled block size.
    testAssertBufferIsSilent(&allocator,
        oversampledContext->silence->outputs.main,
        4 * audioSettings->blockSize);
    testAssertBufferContainsValueOnly(&allocator, 1.0f,
        oversampledContext->unity->outputs.main,
        4 * audioSettings->blockSize);

    sig_SignalContext_destroyOversampled(&allocator, oversampledContext);
}

void test_sig_SignalContext_newOversampled_rejectsInvalidFactor(void) {
    struct sig_Status status;

    for (size_t i = 0; i < NUM_INVALID_OVERSAMPLING_FACTORS; i++) {
        sig_Status_init(&status);
        TEST_ASSERT_NULL(sig_SignalContext_newOversampled(&allocator,
            context, invalidOversamplingFactors[i], &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    }
}

void test_sig_SignalContext_newOversampled_reportsFailedAllocation(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    countingAllocator_reset(1);

    TEST_ASSERT_NULL(sig_SignalContext_newOversampled(&countingAllocator,
        context, 4, &status));

    TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
    TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numAllocations);
    TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numFrees);
}

void* newOversampledSoftClip(struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    (void) maxBlockSize;

    return sig_dsp_SoftClip_newOversampled(allocator, context, design, factor,
        status);
}

void destroySoftClip(struct sig_Allocator* allocator, void* object) {
    sig_dsp_SoftClip_destroy(allocator, (struct sig_dsp_SoftClip*) object);
}

void test_sig_dsp_SoftClip_newOversampled_reportsFailures(void) {
    struct sig_Status status;

    countingAllocator_reset(0);
    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_dsp_SoftClip_newOversampled(&countingAllocator,
        context, NULL, 4, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    for (size_t i = 0; i < NUM_INVALID_OVERSAMPLING_FACTORS; i++) {
        sig_Status_init(&status);
        TEST_ASSERT_NULL(sig_dsp_SoftClip_newOversampled(&countingAllocator,
            context, &sig_oversampling_fir60, invalidOversamplingFactors[i],
            &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    }

    // A constructor that rejects its arguments frees what it allocated.
    TEST_ASSERT_EQUAL_size_t(countingAllocator_numAllocations,
        countingAllocator_numFrees);

    testAssertConstructorReportsFailedAllocations(newOversampledSoftClip,
        destroySoftClip, &sig_oversampling_fir90);
    testAssertConstructorReportsFailedAllocations(newOversampledSoftClip,
        destroySoftClip, &sig_oversampling_iir90);
}

struct sig_SignalContext* newScaledContext(size_t blockSizeRatio,
    float sampleRateRatio) {
    struct sig_AudioSettings* scaledSettings = sig_AudioSettings_new(
        &allocator, NULL);
    scaledSettings->blockSize = audioSettings->blockSize * blockSizeRatio;
    scaledSettings->sampleRate = audioSettings->sampleRate * sampleRateRatio;

    return sig_SignalContext_new(&allocator, scaledSettings, NULL);
}

void test_sig_dsp_Upsample_new_rejectsInvalidArguments(void) {
    struct sig_Status status;
    struct sig_SignalContext* tripleContext = newScaledContext(3, 3.0f);
    struct sig_SignalContext* mismatchedContext = newScaledContext(4, 2.0f);
    struct sig_SignalContext* quadrupleContext = newScaledContext(4, 4.0f);

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_dsp_Upsample_new(&allocator, context, tripleContext,
        &sig_oversampling_iir90, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_dsp_Upsample_new(&allocator, context,
        mismatchedContext, &sig_oversampling_iir90, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_dsp_Upsample_new(&allocator, context,
        quadrupleContext, NULL, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    sig_SignalContext_destroyOversampled(&allocator, tripleContext);
    sig_SignalContext_destroyOversampled(&allocator, mismatchedContext);
    sig_SignalContext_destroyOversampled(&allocator, quadrupleContext);
}

void test_sig_dsp_Downsample_new_rejectsInvalidArguments(void) {
    struct sig_Status status;
    struct sig_SignalContext* tripleContext = newScaledContext(3, 3.0f);
    struct sig_SignalContext* mismatchedContext = newScaledContext(4, 2.0f);
    struct sig_SignalContext* quadrupleContext = newScaledContext(4, 4.0f);

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_dsp_Downsample_new(&allocator, context,
        tripleContext, &sig_oversampling_iir90, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_dsp_Downsample_new(&allocator, context,
        mismatchedContext, &sig_oversampling_iir90, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    sig_Status_init(&status);
    TEST_ASSERT_NULL(sig_dsp_Downsample_new(&allocator, context,
        quadrupleContext, NULL, &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);

    sig_SignalContext_destroyOversampled(&allocator, tripleContext);
    sig_SignalContext_destroyOversampled(&allocator, mismatchedContext);
    sig_SignalContext_destroyOversampled(&allocator, quadrupleContext);
}

// Checks that an oversampled SoftClip has the same output as an ordinary
// SoftClip placed between an Upsample and a Downsample Signal.
void testAssertRegionMatchesOversampledSoftClip(size_t designIdx,
    size_t numStages, float threshold) {
    const struct sig_filter_OversamplingDesign* design =
        oversamplingDesigns[designIdx];
    const uint8_t factor = (uint8_t) (1 << numStages);
    float* in = measurementInput;
    float* expected = measurementOutput;
    float* actual = &measurementOutput[MEASUREMENT_LENGTH];
    struct sig_Status status;
    sig_Status_init(&status);

    struct sig_dsp_SoftClip* oversampledSoftClip =
        sig_dsp_SoftClip_newOversampled(&allocator, measurementContext,
            design, factor, &status);
    oversampledSoftClip->parameters.threshold = threshold;
    processWithSoftClip(oversampledSoftClip, in, MEASUREMENT_LENGTH,
        expected);

    struct sig_SignalContext* oversampledContext =
        sig_SignalContext_newOversampled(&allocator, measurementContext,
            factor, &status);
    struct sig_dsp_Upsample* upsample = sig_dsp_Upsample_new(&allocator,
        measurementContext, oversampledContext, design, &status);
    struct sig_dsp_SoftClip* softClip = sig_dsp_SoftClip_new(&allocator,
        oversampledContext, NULL);
    struct sig_dsp_Downsample* downsample = sig_dsp_Downsample_new(
        &allocator, measurementContext, oversampledContext, design, &status);
    struct sig_List* signals = sig_List_new(&allocator, 3, NULL);
    softClip->parameters.threshold = threshold;
    softClip->inputs.source = upsample->outputs.main;
    downsample->inputs.source = softClip->outputs.main;
    sig_List_append(signals, upsample, &status);
    sig_List_append(signals, softClip, &status);
    sig_List_append(signals, downsample, &status);

    for (size_t n = 0; n < MEASUREMENT_LENGTH; n += MEASUREMENT_BLOCK_SIZE) {
        upsample->inputs.source = &in[n];
        sig_evaluateSignals(signals);
        for (size_t j = 0; j < MEASUREMENT_BLOCK_SIZE; j++) {
            actual[n + j] = FLOAT_ARRAY(downsample->outputs.main)[j];
        }
    }

    TEST_ASSERT_TRUE(dftBinMagnitude(&expected[MEASUREMENT_WARMUP_LENGTH],
        MEASUREMENT_WINDOW_LENGTH, 107) > 100.0);
    TEST_ASSERT_EQUAL_MEMORY_MESSAGE(expected, actual,
        MEASUREMENT_LENGTH * sizeof(float),
        oversamplingMeasurementMessage(designIdx, numStages, "threshold",
            (double) threshold));

    sig_List_destroy(&allocator, signals);
    sig_dsp_Downsample_destroy(&allocator, downsample);
    sig_dsp_SoftClip_destroy(&allocator, softClip);
    sig_dsp_Upsample_destroy(&allocator, upsample);
    sig_SignalContext_destroyOversampled(&allocator, oversampledContext);
    sig_dsp_SoftClip_destroy(&allocator, oversampledSoftClip);
}

void test_sig_dsp_oversampledRegion_matchesOversampledSoftClip(void) {
    newMeasurementContext();
    fillWithTone(measurementInput, MEASUREMENT_LENGTH, 107,
        MEASUREMENT_WINDOW_LENGTH);
    for (size_t n = 0; n < MEASUREMENT_LENGTH; n++) {
        measurementInput[n] *= 2.0f;
    }

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            for (size_t j = 0; j < NUM_SOFT_CLIP_THRESHOLDS; j++) {
                testAssertRegionMatchesOversampledSoftClip(i, numStages,
                    softClipThresholds[j]);
            }
        }
    }

    destroyMeasurementContext();
}

// The oversampled context used by the constructors below.
struct sig_SignalContext* boundaryTestOversampledContext;

void* newUpsampleSignal(struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    (void) factor;
    (void) maxBlockSize;

    return sig_dsp_Upsample_new(allocator, context,
        boundaryTestOversampledContext, design, status);
}

void destroyUpsampleSignal(struct sig_Allocator* allocator, void* object) {
    sig_dsp_Upsample_destroy(allocator, (struct sig_dsp_Upsample*) object);
}

void* newDownsampleSignal(struct sig_Allocator* allocator,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize, struct sig_Status* status) {
    (void) factor;
    (void) maxBlockSize;

    return sig_dsp_Downsample_new(allocator, context,
        boundaryTestOversampledContext, design, status);
}

void destroyDownsampleSignal(struct sig_Allocator* allocator, void* object) {
    sig_dsp_Downsample_destroy(allocator,
        (struct sig_dsp_Downsample*) object);
}

void test_sig_dsp_boundarySignals_reportFailedAllocation(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    boundaryTestOversampledContext = sig_SignalContext_newOversampled(
        &allocator, context, 16, &status);

    testAssertConstructorReportsFailedAllocations(newUpsampleSignal,
        destroyUpsampleSignal, &sig_oversampling_fir90);
    testAssertConstructorReportsFailedAllocations(newUpsampleSignal,
        destroyUpsampleSignal, &sig_oversampling_iir90);
    testAssertConstructorReportsFailedAllocations(newDownsampleSignal,
        destroyDownsampleSignal, &sig_oversampling_fir90);
    testAssertConstructorReportsFailedAllocations(newDownsampleSignal,
        destroyDownsampleSignal, &sig_oversampling_iir90);

    sig_SignalContext_destroyOversampled(&allocator,
        boundaryTestOversampledContext);
}

void test_sig_dsp_oversampledRegion_unconnectedInputsAreSilent(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_SignalContext* oversampledContext =
        sig_SignalContext_newOversampled(&allocator, context, 4, &status);
    struct sig_dsp_Upsample* upsample = sig_dsp_Upsample_new(&allocator,
        context, oversampledContext, &sig_oversampling_fir60, &status);
    struct sig_dsp_Downsample* downsample = sig_dsp_Downsample_new(
        &allocator, context, oversampledContext, &sig_oversampling_fir60,
        &status);
    sig_fillWithValue(upsample->outputs.main,
        oversampledContext->audioSettings->blockSize, 1.0f);
    sig_fillWithValue(downsample->outputs.main, audioSettings->blockSize,
        1.0f);

    // Each Signal reads a whole block of silence at its input's rate.
    upsample->signal.generate(upsample);
    downsample->signal.generate(downsample);

    testAssertBufferIsSilent(&allocator, upsample->outputs.main,
        oversampledContext->audioSettings->blockSize);
    testAssertBufferIsSilent(&allocator, downsample->outputs.main,
        audioSettings->blockSize);
    TEST_ASSERT_EQUAL_PTR(context->silence->outputs.main,
        upsample->inputs.source);
    TEST_ASSERT_EQUAL_PTR(oversampledContext->silence->outputs.main,
        downsample->inputs.source);

    sig_dsp_Downsample_destroy(&allocator, downsample);
    sig_dsp_Upsample_destroy(&allocator, upsample);
    sig_SignalContext_destroyOversampled(&allocator, oversampledContext);
}

// Returns the number of bytes that a constructor allocates.
size_t countRequestedBytes(OversamplingConstructor construct,
    OversamplingDestructor destroy,
    const struct sig_filter_OversamplingDesign* design, uint8_t factor,
    size_t maxBlockSize) {
    struct sig_Status status;
    sig_Status_init(&status);
    countingAllocator_reset(0);

    void* object = construct(&countingAllocator, design, factor, maxBlockSize,
        &status);
    const size_t numBytes = countingAllocator_numBytes;
    TEST_ASSERT_NOT_NULL(object);
    destroy(&countingAllocator, object);

    return numBytes;
}

void test_sig_dsp_boundarySignals_allocateForBaseBlockSize(void) {
    const size_t blockSize = audioSettings->blockSize;
    struct sig_Status status;
    sig_Status_init(&status);

    for (size_t i = 0; i < NUM_OVERSAMPLING_DESIGNS; i++) {
        for (size_t numStages = 1; numStages <= sig_OVERSAMPLING_MAX_STAGES;
            numStages++) {
            const struct sig_filter_OversamplingDesign* design =
                oversamplingDesigns[i];
            const uint8_t factor = (uint8_t) (1 << numStages);
            boundaryTestOversampledContext =
                sig_SignalContext_newOversampled(&allocator, context, factor,
                    &status);

            // Each Signal allocates its struct, one output block, and a
            // cascade whose maximum block size is the base block size.
            TEST_ASSERT_EQUAL_size_t_MESSAGE(
                sizeof(struct sig_dsp_Upsample) +
                blockSize * factor * sizeof(float) +
                countRequestedBytes(newUpsampler, destroyUpsampler, design,
                    factor, blockSize),
                countRequestedBytes(newUpsampleSignal, destroyUpsampleSignal,
                    design, factor, blockSize),
                oversamplingCaseMessage(i, numStages, "Upsample stages",
                    numStages));
            TEST_ASSERT_EQUAL_size_t_MESSAGE(
                sizeof(struct sig_dsp_Downsample) +
                blockSize * sizeof(float) +
                countRequestedBytes(newDownsampler, destroyDownsampler,
                    design, factor, blockSize),
                countRequestedBytes(newDownsampleSignal, destroyDownsampleSignal,
                    design, factor, blockSize),
                oversamplingCaseMessage(i, numStages, "Downsample stages",
                    numStages));

            sig_SignalContext_destroyOversampled(&allocator,
                boundaryTestOversampledContext);
        }
    }
}

void test_sig_dsp_NoiseGate_unconnectedThresholdIsSilent(void) {
    float_array_ptr source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);

    // Construct a NoiseGate from memory that contains
    // a destroyed NoiseGate's threshold connection.
    struct sig_dsp_NoiseGate* destroyed = sig_dsp_NoiseGate_new(&allocator,
        context, NULL);
    destroyed->inputs.threshold = context->unity->outputs.main;
    sig_dsp_NoiseGate_destroy(&allocator, destroyed);
    struct sig_dsp_NoiseGate* noiseGate = sig_dsp_NoiseGate_new(&allocator,
        context, NULL);
    noiseGate->inputs.source = source;

    noiseGate->signal.generate(noiseGate);
    testAssertBufferContainsValueOnly(&allocator, 0.5f,
        noiseGate->outputs.main, audioSettings->blockSize);

    sig_dsp_NoiseGate_destroy(&allocator, noiseGate);
    sig_AudioBlock_destroy(&allocator, source);
}

struct sig_test_Amplifier_Inputs {
    float_array_ptr source;
    float_array_ptr gain;
};

struct sig_test_Amplifier_Parameters {
    float offset;
};

struct sig_test_Amplifier_Outputs {
    float_array_ptr main;
    float_array_ptr inverted;
};

struct sig_test_Amplifier {
    struct sig_Signal signal;
    struct sig_test_Amplifier_Inputs inputs;
    struct sig_test_Amplifier_Parameters parameters;
    struct sig_test_Amplifier_Outputs outputs;
};

extern const struct sig_spec_Signal sig_test_Amplifier_spec;

void sig_test_Amplifier_generate(void* signal) {
    struct sig_test_Amplifier* self = (struct sig_test_Amplifier*) signal;

    for (size_t i = 0; i < self->signal.audioSettings->blockSize; i++) {
        float value = FLOAT_ARRAY(self->inputs.source)[i] *
            FLOAT_ARRAY(self->inputs.gain)[i] + self->parameters.offset;
        FLOAT_ARRAY(self->outputs.main)[i] = value;
        FLOAT_ARRAY(self->outputs.inverted)[i] = -value;
    }
}

const struct sig_spec_Port sig_test_Amplifier_inputs[] = {
    sig_spec_INPUT(sig_test_Amplifier, source, 0.0f),
    sig_spec_INPUT(sig_test_Amplifier, gain, 1.0f),
    sig_spec_PARAMETER(sig_test_Amplifier, offset, 0.25f)
};

const struct sig_spec_Port sig_test_Amplifier_outputs[] = {
    sig_spec_OUTPUT(sig_test_Amplifier, main),
    sig_spec_OUTPUT(sig_test_Amplifier, inverted)
};

const struct sig_spec_Signal sig_test_Amplifier_spec = {
    .name = "sig.test.amplifier",
    .size = sizeof(struct sig_test_Amplifier),
    .inputs = sig_test_Amplifier_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_test_Amplifier_inputs),
    .outputs = sig_test_Amplifier_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_test_Amplifier_outputs),
    .generate = sig_test_Amplifier_generate
};

struct sig_test_Amplifier* newAmplifier(void) {
    return sig_Signal_new(&allocator, context, &sig_test_Amplifier_spec,
        NULL);
}

void testAssertBlockContainsValueOnly(float expected, float_array_ptr actual) {
    testAssertBufferContainsValueOnly(&allocator, expected, actual,
        audioSettings->blockSize);
}

void test_sig_Signal_new_setsDefaults(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_test_Amplifier* amplifier = sig_Signal_new(&allocator,
        context, &sig_test_Amplifier_spec, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);

    amplifier->signal.generate(amplifier);
    testAssertBlockContainsValueOnly(0.25f, amplifier->outputs.main);
    testAssertBlockContainsValueOnly(-0.25f, amplifier->outputs.inverted);

    // The gain input is connected to unity,
    // so the source is only offset.
    amplifier->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 2.0f, NULL);
    amplifier->signal.generate(amplifier);
    testAssertBlockContainsValueOnly(2.25f, amplifier->outputs.main);
}

void test_sig_Signal_new_setsDefaultsOfEveryType(void) {
    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec = sig_dsp_vocabulary.entries[i].spec;
        void* signal = sig_Signal_new(&allocator, context, spec, NULL);

        for (size_t j = 0; j < spec->numInputs; j++) {
            const struct sig_spec_Port* input = &spec->inputs[j];
            float* value = input->rate == SIG_SPEC_PORT_RATE_CONTROL ?
                sig_spec_valueAt(signal, input) :
                FLOAT_ARRAY(*sig_spec_blockAt(signal, input));

            char message[128];
            snprintf(message, sizeof(message), "%s %s", spec->name,
                input->name);
            TEST_ASSERT_EQUAL_FLOAT_MESSAGE(input->defaultValue, value[0],
                message);
        }

        sig_Signal_destroy(&allocator, signal);
    }
}

void test_sig_Signal_destroy_freesSignalAndOutputs(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    countingAllocator_reset(0);
    void* amplifier = sig_Signal_new(&countingAllocator, context,
        &sig_test_Amplifier_spec, &status);

    sig_Signal_destroy(&countingAllocator, amplifier);

    // The Signal's struct and its two outputs.
    TEST_ASSERT_EQUAL_size_t(3, countingAllocator_numAllocations);
    TEST_ASSERT_EQUAL_size_t(3, countingAllocator_numFrees);
}

void test_sig_dsp_Oscillator_destroy_freesSignalAndOutputs(void) {
    countingAllocator_reset(0);

    sig_dsp_SineOscillator_destroy(&countingAllocator,
        sig_dsp_SineOscillator_new(&countingAllocator, context, NULL));
    sig_dsp_LFTriangle_destroy(&countingAllocator,
        sig_dsp_LFTriangle_new(&countingAllocator, context, NULL));

    // Each Signal's struct and its two outputs.
    TEST_ASSERT_EQUAL_size_t(6, countingAllocator_numAllocations);
    TEST_ASSERT_EQUAL_size_t(6, countingAllocator_numFrees);
}

void test_sig_Signal_new_reportsFailedAllocations(void) {
    // The Signal's struct and its two outputs.
    const size_t numRequests = 3;

    for (size_t i = 1; i <= numRequests; i++) {
        struct sig_Status status;
        sig_Status_init(&status);
        countingAllocator_reset(i);

        TEST_ASSERT_NULL(sig_Signal_new(&countingAllocator, context,
            &sig_test_Amplifier_spec, &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
        TEST_ASSERT_EQUAL_size_t(i - 1, countingAllocator_numAllocations);
        TEST_ASSERT_EQUAL_size_t(i - 1, countingAllocator_numFrees);
    }
}

void test_sig_dsp_vocabulary_describesType(void) {
    const struct sig_spec_VocabularyEntry* mul = NULL;
    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const struct sig_spec_VocabularyEntry* entry =
            &sig_dsp_vocabulary.entries[i];
        if (strcmp(entry->spec->name, "sig.dsp.mul") == 0) {
            mul = entry;
        }
    }

    TEST_ASSERT_NOT_NULL(mul);
    TEST_ASSERT_EQUAL_PTR(&sig_dsp_Mul_spec, mul->spec);
    TEST_ASSERT_EQUAL_STRING("sig_dsp_Mul_spec", mul->symbol);
}

void test_sig_dsp_vocabulary_namesAreUnique(void) {
    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const char* name = sig_dsp_vocabulary.entries[i].spec->name;
        for (size_t j = i + 1; j < sig_dsp_vocabulary.numEntries; j++) {
            TEST_ASSERT_TRUE_MESSAGE(
                strcmp(name, sig_dsp_vocabulary.entries[j].spec->name) != 0,
                name);
        }
    }
}

void test_sig_dsp_vocabulary_createsAndDestroysEveryType(void) {
    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec = sig_dsp_vocabulary.entries[i].spec;
        struct sig_Status status;
        sig_Status_init(&status);
        countingAllocator_reset(0);

        void* signal = sig_Signal_new(&countingAllocator, context, spec,
            &status);
        TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result,
            spec->name);
        TEST_ASSERT_NOT_NULL_MESSAGE(signal, spec->name);

        sig_Signal_destroy(&countingAllocator, signal);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(countingAllocator_numAllocations,
            countingAllocator_numFrees, spec->name);
    }
}

void test_sig_dsp_vocabulary_everyTypeGeneratesFiniteDefaultOutput(void) {
    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec = sig_dsp_vocabulary.entries[i].spec;
        void* signal = sig_Signal_new(&allocator, context, spec, NULL);

        ((struct sig_Signal*) signal)->generate(signal);

        for (size_t j = 0; j < spec->numOutputs; j++) {
            const struct sig_spec_Port* output = &spec->outputs[j];
            char message[128];
            snprintf(message, sizeof(message), "%s %s", spec->name,
                output->name);
            const float* samples = FLOAT_ARRAY(
                *sig_spec_blockAt(signal, output));
            for (size_t k = 0; k < audioSettings->blockSize; k++) {
                TEST_ASSERT_TRUE_MESSAGE(isfinite(samples[k]), message);
            }
        }

        sig_Signal_destroy(&allocator, signal);
    }
}

void test_sig_Signal_set(void) {
    struct sig_Status status;
    struct sig_test_Amplifier* amplifier = newAmplifier();

    sig_Status_init(&status);
    sig_Signal_set(amplifier, "offset", 0.5f, &status);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    amplifier->signal.generate(amplifier);
    testAssertBlockContainsValueOnly(0.5f, amplifier->outputs.main);
}

struct sig_Signal* newSignalWithoutSpec(void) {
    struct sig_Signal* signal = sig_MALLOC(&allocator, struct sig_Signal);
    signal->audioSettings = audioSettings;
    signal->generate = NULL;
    signal->spec = NULL;

    return signal;
}

void setAndAssertResult(enum sig_Result expected, void* signal,
    const char* name) {
    struct sig_Status status;
    sig_Status_init(&status);
    sig_Signal_set(signal, name, 42.0f, &status);
    TEST_ASSERT_EQUAL_MESSAGE(expected, status.result, name);
}

void test_sig_Signal_set_rejectsInvalidArguments(void) {
    struct sig_test_Amplifier* amplifier = newAmplifier();
    // This input is audio rate.
    setAndAssertResult(SIG_ERROR_INVALID_ARGUMENT, amplifier, "gain");

    // The Signal's inputs and parameters are unchanged.
    amplifier->signal.generate(amplifier);
    testAssertBlockContainsValueOnly(0.25f, amplifier->outputs.main);

    setAndAssertResult(SIG_ERROR_INVALID_ARGUMENT, newSignalWithoutSpec(),
        "offset");
}

void test_sig_Signal_set_reportsMissingName(void) {
    struct sig_test_Amplifier* amplifier = newAmplifier();
    setAndAssertResult(SIG_ERROR_NAME_NOT_FOUND, amplifier, "missing");
    setAndAssertResult(SIG_ERROR_NAME_NOT_FOUND, amplifier, "main");
}

void test_sig_Signal_connect(void) {
    struct sig_Status status;
    struct sig_test_Amplifier* source = newAmplifier();
    struct sig_test_Amplifier* reader = newAmplifier();

    sig_Status_init(&status);
    sig_Signal_connect(source, "inverted", reader, "source", &status);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    source->parameters.offset = 2.0f;
    source->signal.generate(source);
    reader->signal.generate(reader);
    testAssertBlockContainsValueOnly(-1.75f, reader->outputs.main);
}

void connectAndAssertResult(enum sig_Result expected, void* source,
    const char* outputName, void* reader, const char* inputName) {
    struct sig_Status status;
    sig_Status_init(&status);
    sig_Signal_connect(source, outputName, reader, inputName, &status);
    TEST_ASSERT_EQUAL(expected, status.result);
}

void test_sig_Signal_connect_rejectsInvalidArguments(void) {
    struct sig_test_Amplifier* source = newAmplifier();
    struct sig_test_Amplifier* reader = newAmplifier();
    // This parameter is control rate.
    connectAndAssertResult(SIG_ERROR_INVALID_ARGUMENT, source, "main",
        reader, "offset");

    connectAndAssertResult(SIG_ERROR_INVALID_ARGUMENT,
        newSignalWithoutSpec(), "main", reader, "source");
    connectAndAssertResult(SIG_ERROR_INVALID_ARGUMENT, source, "main",
        newSignalWithoutSpec(), "source");

    // The reader's inputs and parameters are unchanged.
    reader->signal.generate(reader);
    testAssertBlockContainsValueOnly(0.25f, reader->outputs.main);
}

void test_sig_Signal_connect_reportsMissingName(void) {
    struct sig_test_Amplifier* source = newAmplifier();
    struct sig_test_Amplifier* reader = newAmplifier();
    connectAndAssertResult(SIG_ERROR_NAME_NOT_FOUND, source, "missing",
        reader, "source");
    connectAndAssertResult(SIG_ERROR_NAME_NOT_FOUND, source, "main", reader,
        "missing");
    connectAndAssertResult(SIG_ERROR_NAME_NOT_FOUND, source, "gain", reader,
        "source");
}

void setAndAssertSuccess(void* signal, const char* name, float value) {
    struct sig_Status status;
    sig_Status_init(&status);
    sig_Signal_set(signal, name, value, &status);
    TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result, name);
}

void connectAndAssertSuccess(void* source, const char* outputName, void* reader,
    const char* inputName) {
    struct sig_Status status;
    sig_Status_init(&status);
    sig_Signal_connect(source, outputName, reader, inputName, &status);
    TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result, inputName);
}

void connectValueAndAssertSuccess(float value, void* reader,
    const char* inputName) {
    struct sig_test_Amplifier* source = newAmplifier();
    setAndAssertSuccess(source, "offset", value);
    source->signal.generate(source);
    connectAndAssertSuccess(source, "main", reader, inputName);
}

float_array_ptr newPatternBlock(const float pattern[4]) {
    float_array_ptr block = sig_AudioBlock_new(&allocator, audioSettings, NULL);
    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        FLOAT_ARRAY(block)[i] = pattern[i % 4];
    }

    return block;
}

void testAssertBlockRepeatsPattern(const float expected[4],
    float_array_ptr actual) {
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(FLOAT_ARRAY(newPatternBlock(expected)),
        FLOAT_ARRAY(actual), audioSettings->blockSize);
}

void test_sig_dsp_Abs(void) {
    const float source[4] = {-0.5f, 0.0f, 0.25f, -2.0f};
    const float expected[4] = {0.5f, 0.0f, 0.25f, 2.0f};
    struct sig_dsp_Abs* abs = sig_dsp_Abs_new(&allocator, context, NULL);
    abs->inputs.source = newPatternBlock(source);

    abs->signal.generate(abs);

    testAssertBlockRepeatsPattern(expected, abs->outputs.main);
}

void test_sig_dsp_Abs_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Abs* abs = sig_dsp_Abs_new(&allocator, context, NULL);

    abs->signal.generate(abs);

    testAssertBlockContainsValueOnly(0.0f, abs->outputs.main);
}

void test_sig_dsp_Clamp_new_clampsToUnitRange(void) {
    struct sig_dsp_Clamp* clamp = sig_dsp_Clamp_new(&allocator, context, NULL);
    clamp->inputs.source = sig_AudioBlock_new(&allocator, audioSettings, NULL);
    FLOAT_ARRAY(clamp->inputs.source)[0] = -0.5f;
    FLOAT_ARRAY(clamp->inputs.source)[1] = 0.5f;
    FLOAT_ARRAY(clamp->inputs.source)[2] = 1.5f;

    clamp->signal.generate(clamp);

    float expected[3] = {0.0f, 0.5f, 1.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(clamp->outputs.main),
        3);
}

void test_sig_dsp_Clamp_changesRange(void) {
    const float source[4] = {-2.0f, -0.25f, 0.25f, 2.0f};
    const float expected[4] = {-0.5f, -0.25f, 0.125f, 0.125f};
    struct sig_dsp_Clamp* clamp = sig_dsp_Clamp_new(&allocator, context, NULL);
    clamp->inputs.source = newPatternBlock(source);
    clamp->signal.generate(clamp);

    clamp->parameters.min = -0.5f;
    clamp->parameters.max = 0.125f;
    clamp->signal.generate(clamp);

    testAssertBlockRepeatsPattern(expected, clamp->outputs.main);
}

void test_sig_dsp_Clamp_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Clamp* clamp = sig_dsp_Clamp_new(&allocator, context, NULL);

    clamp->signal.generate(clamp);

    testAssertBlockContainsValueOnly(0.0f, clamp->outputs.main);
}

void test_sig_dsp_ScaleOffset_new_passesSourceThrough(void) {
    struct sig_dsp_ScaleOffset* scaleOffset = sig_dsp_ScaleOffset_new(
        &allocator, context, NULL);
    scaleOffset->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 3.0f, NULL);

    scaleOffset->signal.generate(scaleOffset);

    testAssertBlockContainsValueOnly(3.0f, scaleOffset->outputs.main);
}

void test_sig_dsp_ScaleOffset_changesParameters(void) {
    const float source[4] = {-1.0f, 0.0f, 0.5f, 3.0f};
    const float expected[4] = {2.25f, 0.25f, -0.75f, -5.75f};
    struct sig_dsp_ScaleOffset* scaleOffset = sig_dsp_ScaleOffset_new(
        &allocator, context, NULL);
    scaleOffset->inputs.source = newPatternBlock(source);
    scaleOffset->signal.generate(scaleOffset);

    scaleOffset->parameters.scale = -2.0f;
    scaleOffset->parameters.offset = 0.25f;
    scaleOffset->signal.generate(scaleOffset);

    testAssertBlockRepeatsPattern(expected, scaleOffset->outputs.main);
}

void test_sig_dsp_ScaleOffset_unconnectedSourceIsSilent(void) {
    struct sig_dsp_ScaleOffset* scaleOffset = sig_dsp_ScaleOffset_new(
        &allocator, context, NULL);

    scaleOffset->signal.generate(scaleOffset);

    testAssertBlockContainsValueOnly(0.0f, scaleOffset->outputs.main);
}

void test_sig_dsp_Add(void) {
    const float left[4] = {1.0f, -2.0f, 0.5f, 3.0f};
    const float right[4] = {2.0f, 0.5f, -0.5f, 4.0f};
    const float expected[4] = {3.0f, -1.5f, 0.0f, 7.0f};
    struct sig_dsp_BinaryOp* add = sig_dsp_Add_new(&allocator, context, NULL);
    add->inputs.left = newPatternBlock(left);
    add->inputs.right = newPatternBlock(right);

    add->signal.generate(add);

    testAssertBlockRepeatsPattern(expected, add->outputs.main);
}

void test_sig_dsp_Sub(void) {
    const float left[4] = {1.0f, -2.0f, 0.5f, 3.0f};
    const float right[4] = {2.0f, 0.5f, -0.5f, 4.0f};
    const float expected[4] = {-1.0f, -2.5f, 1.0f, -1.0f};
    struct sig_dsp_BinaryOp* sub = sig_dsp_Sub_new(&allocator, context, NULL);
    sub->inputs.left = newPatternBlock(left);
    sub->inputs.right = newPatternBlock(right);

    sub->signal.generate(sub);

    testAssertBlockRepeatsPattern(expected, sub->outputs.main);
}

void test_sig_dsp_Mul_multipliesEachSample(void) {
    const float left[4] = {1.0f, -2.0f, 0.5f, 3.0f};
    const float right[4] = {2.0f, 0.5f, -0.5f, 4.0f};
    const float expected[4] = {2.0f, -1.0f, -0.25f, 12.0f};
    struct sig_dsp_BinaryOp* mul = sig_dsp_Mul_new(&allocator, context, NULL);
    mul->inputs.left = newPatternBlock(left);
    mul->inputs.right = newPatternBlock(right);

    mul->signal.generate(mul);

    testAssertBlockRepeatsPattern(expected, mul->outputs.main);
}

void test_sig_dsp_Mul_unconnectedRightDoesNotScale(void) {
    struct sig_dsp_BinaryOp* mul = sig_dsp_Mul_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(3.0f, mul, "left");
    mul->signal.generate(mul);
    testAssertBlockContainsValueOnly(3.0f, mul->outputs.main);
}

void test_sig_dsp_Div(void) {
    const float left[4] = {1.0f, -2.0f, 0.5f, 3.0f};
    const float right[4] = {2.0f, 0.5f, -0.5f, 4.0f};
    const float expected[4] = {0.5f, -4.0f, -1.0f, 0.75f};
    struct sig_dsp_BinaryOp* div = sig_dsp_Div_new(&allocator, context, NULL);
    div->inputs.left = newPatternBlock(left);
    div->inputs.right = newPatternBlock(right);

    div->signal.generate(div);

    testAssertBlockRepeatsPattern(expected, div->outputs.main);
}

void test_sig_dsp_Div_unconnectedRightDoesNotScale(void) {
    struct sig_dsp_BinaryOp* div = sig_dsp_Div_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(3.0f, div, "left");
    div->signal.generate(div);
    testAssertBlockContainsValueOnly(3.0f, div->outputs.main);
}

void test_sig_dsp_BinaryOp_unconnectedInputsAreSilent(void) {
    struct sig_dsp_BinaryOp* leftOnly = sig_dsp_Add_new(&allocator, context,
        NULL);
    leftOnly->inputs.left = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 3.0f, NULL);
    leftOnly->signal.generate(leftOnly);
    testAssertBlockContainsValueOnly(3.0f, leftOnly->outputs.main);

    struct sig_dsp_BinaryOp* rightOnly = sig_dsp_Add_new(&allocator, context,
        NULL);
    rightOnly->inputs.right = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 3.0f, NULL);
    rightOnly->signal.generate(rightOnly);
    testAssertBlockContainsValueOnly(3.0f, rightOnly->outputs.main);
}

void test_sig_dsp_Invert(void) {
    const float source[4] = {-0.5f, 0.0f, 0.25f, 2.0f};
    const float expected[4] = {0.5f, 0.0f, -0.25f, -2.0f};
    struct sig_dsp_Invert* invert = sig_dsp_Invert_new(&allocator, context,
        NULL);
    invert->inputs.source = newPatternBlock(source);

    invert->signal.generate(invert);

    testAssertBlockRepeatsPattern(expected, invert->outputs.main);
}

void test_sig_dsp_Invert_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Invert* invert = sig_dsp_Invert_new(&allocator, context,
        NULL);

    invert->signal.generate(invert);

    testAssertBlockContainsValueOnly(0.0f, invert->outputs.main);
}

void test_sig_dsp_Detent_new_snapsWithinOneHundredth(void) {
    const float source[4] = {0.995f, 1.5f, -2.008f, 0.02f};
    const float expected[4] = {1.0f, 1.5f, -2.0f, 0.02f};
    struct sig_dsp_Detent* detent = sig_dsp_Detent_new(&allocator, context,
        NULL);
    detent->inputs.source = newPatternBlock(source);

    detent->signal.generate(detent);

    testAssertBlockRepeatsPattern(expected, detent->outputs.main);
}

void test_sig_dsp_Detent_changesTolerance(void) {
    const float source[4] = {0.95f, 1.5f, -2.08f, 0.2f};
    const float expected[4] = {1.0f, 1.5f, -2.0f, 0.2f};
    struct sig_dsp_Detent* detent = sig_dsp_Detent_new(&allocator, context,
        NULL);
    detent->inputs.source = newPatternBlock(source);
    detent->signal.generate(detent);

    detent->parameters.tolerance = 0.1f;
    detent->signal.generate(detent);

    testAssertBlockRepeatsPattern(expected, detent->outputs.main);
}

void test_sig_dsp_Detent_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Detent* detent = sig_dsp_Detent_new(&allocator, context,
        NULL);

    detent->signal.generate(detent);

    testAssertBlockContainsValueOnly(0.0f, detent->outputs.main);
}

void test_sig_dsp_LinearMap_new_passesBipolarRangeThrough(void) {
    const float source[4] = {-1.0f, 0.0f, 0.5f, 1.0f};
    struct sig_dsp_LinearMap* map = sig_dsp_LinearMap_new(&allocator, context,
        NULL);
    map->inputs.source = newPatternBlock(source);

    map->signal.generate(map);

    testAssertBlockRepeatsPattern(source, map->outputs.main);
}

void test_sig_dsp_LinearMap_clampsToSourceRange(void) {
    const float source[4] = {-2.0f, -1.0f, 1.0f, 2.0f};
    const float expected[4] = {-1.0f, -1.0f, 1.0f, 1.0f};
    struct sig_dsp_LinearMap* map = sig_dsp_LinearMap_new(&allocator, context,
        NULL);
    map->inputs.source = newPatternBlock(source);

    map->signal.generate(map);

    testAssertBlockRepeatsPattern(expected, map->outputs.main);
}

void test_sig_dsp_LinearMap_changesRanges(void) {
    const float source[4] = {0.0f, 1.0f, 2.0f, 4.0f};
    const float expected[4] = {20.0f, 17.5f, 15.0f, 10.0f};
    struct sig_dsp_LinearMap* map = sig_dsp_LinearMap_new(&allocator, context,
        NULL);
    map->inputs.source = newPatternBlock(source);
    map->signal.generate(map);

    map->parameters.fromMin = 0.0f;
    map->parameters.fromMax = 4.0f;
    map->parameters.toMin = 20.0f;
    map->parameters.toMax = 10.0f;
    map->signal.generate(map);

    testAssertBlockRepeatsPattern(expected, map->outputs.main);
}

void test_sig_dsp_LinearMap_unconnectedSourceIsSilent(void) {
    struct sig_dsp_LinearMap* map = sig_dsp_LinearMap_new(&allocator, context,
        NULL);

    map->signal.generate(map);

    testAssertBlockContainsValueOnly(0.0f, map->outputs.main);
}

void test_sig_dsp_LinearToFreq_new_isCenteredOnMiddleC(void) {
    const float source[4] = {-1.0f, 0.0f, 1.0f, 2.0f};
    const float expected[4] = {130.8128f, 261.6256f, 523.2512f, 1046.5024f};
    struct sig_dsp_LinearToFreq* freq = sig_dsp_LinearToFreq_new(&allocator,
        context, NULL);
    freq->inputs.source = newPatternBlock(source);

    freq->signal.generate(freq);

    testAssertBlockRepeatsPattern(expected, freq->outputs.main);
}

void test_sig_dsp_LinearToFreq_changesMiddleFreq(void) {
    const float source[4] = {-1.0f, 0.0f, 1.0f, 2.0f};
    const float expected[4] = {220.0f, 440.0f, 880.0f, 1760.0f};
    struct sig_dsp_LinearToFreq* freq = sig_dsp_LinearToFreq_new(&allocator,
        context, NULL);
    freq->inputs.source = newPatternBlock(source);
    freq->signal.generate(freq);

    freq->parameters.middleFreq = 440.0f;
    freq->signal.generate(freq);

    testAssertBlockRepeatsPattern(expected, freq->outputs.main);
}

void test_sig_dsp_LinearToFreq_unconnectedSourceIsMiddleC(void) {
    struct sig_dsp_LinearToFreq* freq = sig_dsp_LinearToFreq_new(&allocator,
        context, NULL);

    freq->signal.generate(freq);

    testAssertBlockContainsValueOnly(261.6256f, freq->outputs.main);
}

void test_sig_dsp_Tanh(void) {
    const float source[4] = {-1.0f, 0.0f, 0.5f, 3.0f};
    const float expected[4] = {-0.76159416f, 0.0f, 0.46211716f, 0.99505475f};
    struct sig_dsp_Tanh* saturator = sig_dsp_Tanh_new(&allocator, context,
        NULL);
    saturator->inputs.source = newPatternBlock(source);

    saturator->signal.generate(saturator);

    testAssertBlockRepeatsPattern(expected, saturator->outputs.main);
}

void test_sig_dsp_Tanh_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Tanh* saturator = sig_dsp_Tanh_new(&allocator, context,
        NULL);

    saturator->signal.generate(saturator);

    testAssertBlockContainsValueOnly(0.0f, saturator->outputs.main);
}

void test_sig_dsp_Branch(void) {
    const float condition[4] = {-1.0f, 0.0f, 0.5f, 2.0f};
    const float on[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float off[4] = {5.0f, 6.0f, 7.0f, 8.0f};
    const float expected[4] = {5.0f, 6.0f, 3.0f, 4.0f};
    struct sig_dsp_Branch* branch = sig_dsp_Branch_new(&allocator, context,
        NULL);
    branch->inputs.condition = newPatternBlock(condition);
    branch->inputs.on = newPatternBlock(on);
    branch->inputs.off = newPatternBlock(off);

    branch->signal.generate(branch);

    testAssertBlockRepeatsPattern(expected, branch->outputs.main);
}

void test_sig_dsp_Branch_unconnectedConditionIsSilent(void) {
    struct sig_dsp_Branch* branch = sig_dsp_Branch_new(&allocator, context,
        NULL);
    branch->inputs.on = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        3.0f, NULL);
    branch->inputs.off = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        2.0f, NULL);

    branch->signal.generate(branch);

    testAssertBlockContainsValueOnly(2.0f, branch->outputs.main);
}

void test_sig_dsp_Branch_unconnectedOnAndOffAreSilent(void) {
    const float condition[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    struct sig_dsp_Branch* branch = sig_dsp_Branch_new(&allocator, context,
        NULL);
    branch->inputs.condition = newPatternBlock(condition);

    branch->signal.generate(branch);

    testAssertBlockContainsValueOnly(0.0f, branch->outputs.main);
}

void test_sig_dsp_Sine(void) {
    const float source[4] = {0.0f, sig_PI / 2.0f, -sig_PI / 2.0f, 1.0f};
    const float expected[4] = {0.0f, 1.0f, -1.0f, 0.84147098f};
    struct sig_dsp_Sine* sine = sig_dsp_Sine_new(&allocator, context, NULL);
    sine->inputs.source = newPatternBlock(source);

    sine->signal.generate(sine);

    testAssertBlockRepeatsPattern(expected, sine->outputs.main);
}

void test_sig_dsp_Sine_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Sine* sine = sig_dsp_Sine_new(&allocator, context, NULL);

    sine->signal.generate(sine);

    testAssertBlockContainsValueOnly(0.0f, sine->outputs.main);
}

void test_sig_dsp_LinearXFade(void) {
    const float left[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float right[4] = {5.0f, 6.0f, 7.0f, 8.0f};
    const float mix[4] = {-1.0f, 0.0f, 0.5f, 1.0f};
    const float expected[4] = {1.0f, 4.0f, 6.0f, 8.0f};
    struct sig_dsp_LinearXFade* fade = sig_dsp_LinearXFade_new(&allocator,
        context, NULL);
    fade->inputs.left = newPatternBlock(left);
    fade->inputs.right = newPatternBlock(right);
    fade->inputs.mix = newPatternBlock(mix);

    fade->signal.generate(fade);

    testAssertBlockRepeatsPattern(expected, fade->outputs.main);
}

void test_sig_dsp_LinearXFade_clampsMix(void) {
    const float left[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    const float right[4] = {5.0f, 5.0f, 5.0f, 5.0f};
    const float mix[4] = {-3.0f, -1.5f, 1.5f, 3.0f};
    const float expected[4] = {1.0f, 1.0f, 5.0f, 5.0f};
    struct sig_dsp_LinearXFade* fade = sig_dsp_LinearXFade_new(&allocator,
        context, NULL);
    fade->inputs.left = newPatternBlock(left);
    fade->inputs.right = newPatternBlock(right);
    fade->inputs.mix = newPatternBlock(mix);

    fade->signal.generate(fade);

    testAssertBlockRepeatsPattern(expected, fade->outputs.main);
}

void test_sig_dsp_LinearXFade_unconnectedMixIsCentered(void) {
    struct sig_dsp_LinearXFade* fade = sig_dsp_LinearXFade_new(&allocator,
        context, NULL);
    fade->inputs.left = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        1.0f, NULL);
    fade->inputs.right = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        5.0f, NULL);

    fade->signal.generate(fade);

    testAssertBlockContainsValueOnly(3.0f, fade->outputs.main);
}

void test_sig_dsp_LinearXFade_unconnectedLeftAndRightAreSilent(void) {
    const float mix[4] = {-1.0f, 0.0f, 0.5f, 1.0f};
    struct sig_dsp_LinearXFade* fade = sig_dsp_LinearXFade_new(&allocator,
        context, NULL);
    fade->inputs.mix = newPatternBlock(mix);

    fade->signal.generate(fade);

    testAssertBlockContainsValueOnly(0.0f, fade->outputs.main);
}

void test_sig_dsp_SineWavefolder(void) {
    const float source[4] = {-0.5f, 0.25f, 0.5f, 1.0f};
    const float gain[4] = {1.0f, 2.0f, 0.5f, 1.0f};
    const float factor[4] = {sig_PI, sig_TWOPI, sig_PI, sig_PI / 2.0f};
    const float expected[4] = {-1.5f, 2.25f, 1.0f, 2.0f};
    struct sig_dsp_SineWavefolder* folder = sig_dsp_SineWavefolder_new(
        &allocator, context, NULL);
    folder->inputs.source = newPatternBlock(source);
    folder->inputs.gain = newPatternBlock(gain);
    folder->inputs.factor = newPatternBlock(factor);

    folder->signal.generate(folder);

    testAssertBlockRepeatsPattern(expected, folder->outputs.main);
}

void test_sig_dsp_SineWavefolder_unconnectedSourceIsSilent(void) {
    struct sig_dsp_SineWavefolder* folder = sig_dsp_SineWavefolder_new(
        &allocator, context, NULL);
    folder->inputs.gain = context->unity->outputs.main;
    folder->inputs.factor = context->unity->outputs.main;

    folder->signal.generate(folder);

    testAssertBlockContainsValueOnly(0.0f, folder->outputs.main);
}

void test_sig_dsp_SineWavefolder_new_foldsAtUnityGain(void) {
    struct sig_dsp_SineWavefolder* folder = sig_dsp_SineWavefolder_new(
        &allocator, context, NULL);
    connectValueAndAssertSuccess(0.5f, folder, "source");
    connectValueAndAssertSuccess(sig_PI, folder, "factor");

    folder->signal.generate(folder);

    testAssertBlockContainsValueOnly(1.5f, folder->outputs.main);
}

void test_sig_dsp_SineWavefolder_unconnectedFactorDoesNotFold(void) {
    struct sig_dsp_SineWavefolder* folder = sig_dsp_SineWavefolder_new(
        &allocator, context, NULL);
    folder->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    folder->inputs.gain = context->unity->outputs.main;

    folder->signal.generate(folder);

    testAssertBlockContainsValueOnly(0.5f, folder->outputs.main);
}

void test_sig_dsp_EMA_stepResponse(void) {
    const float expected[4] = {0.1f, 0.19f, 0.271f, 0.3439f};
    struct sig_dsp_EMA* ema = sig_dsp_EMA_new(&allocator, context, NULL);
    ema->inputs.source = context->unity->outputs.main;

    ema->signal.generate(ema);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(ema->outputs.main), 4);

    ema->signal.generate(ema);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.9943f,
        FLOAT_ARRAY(ema->outputs.main)[0]);
}

void test_sig_dsp_EMA_changesAlpha(void) {
    const float source[4] = {-1.0f, 0.5f, 2.0f, -3.0f};
    struct sig_dsp_EMA* ema = sig_dsp_EMA_new(&allocator, context, NULL);
    ema->inputs.source = newPatternBlock(source);
    ema->signal.generate(ema);

    // An alpha of 1.0 does not filter.
    ema->parameters.alpha = 1.0f;
    ema->signal.generate(ema);

    testAssertBlockRepeatsPattern(source, ema->outputs.main);
}

void test_sig_dsp_EMA_unconnectedSourceIsSilent(void) {
    struct sig_dsp_EMA* ema = sig_dsp_EMA_new(&allocator, context, NULL);

    ema->signal.generate(ema);

    testAssertBlockContainsValueOnly(0.0f, ema->outputs.main);
}

void generateAndAssertLastSample(float expected, size_t numBlocks,
    void* signal, float_array_ptr output) {
    for (size_t i = 0; i < numBlocks; i++) {
        ((struct sig_Signal*) signal)->generate(signal);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.0001f, expected,
        FLOAT_ARRAY(output)[audioSettings->blockSize - 1]);
}

// The Smooth Signal must be at rest, and numBlocks must be
// the even number of blocks in its smoothing time.
void generateAndAssertSmoothStepResponse(struct sig_dsp_Smooth* smooth,
    size_t numBlocks) {
    smooth->inputs.source = context->unity->outputs.main;

    // The output is 30 dB from its target after half of the smoothing time,
    // and 60 dB from it after all of the smoothing time.
    generateAndAssertLastSample(0.9684f, numBlocks / 2, smooth,
        smooth->outputs.main);
    generateAndAssertLastSample(0.999f, numBlocks / 2, smooth,
        smooth->outputs.main);
}

void test_sig_dsp_Smooth_stepResponse(void) {
    struct sig_dsp_Smooth* smooth = sig_dsp_Smooth_new(&allocator, context,
        NULL);

    // The default time is 10 ms, and each block is 1 ms long.
    generateAndAssertSmoothStepResponse(smooth, 10);
}

void test_sig_dsp_Smooth_changesTime(void) {
    struct sig_dsp_Smooth* smooth = sig_dsp_Smooth_new(&allocator, context,
        NULL);
    smooth->signal.generate(smooth);

    smooth->parameters.time = 0.002f;

    generateAndAssertSmoothStepResponse(smooth, 2);
}

void test_sig_dsp_Smooth_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Smooth* smooth = sig_dsp_Smooth_new(&allocator, context,
        NULL);

    smooth->signal.generate(smooth);

    testAssertBlockContainsValueOnly(0.0f, smooth->outputs.main);
}

void test_sig_dsp_ToggleGate(void) {
    struct sig_dsp_ToggleGate* gate = sig_dsp_ToggleGate_new(&allocator,
        context, NULL);
    gate->inputs.trigger = sig_AudioBlock_newSilent(&allocator, audioSettings,
        NULL);
    float* trigger = FLOAT_ARRAY(gate->inputs.trigger);
    trigger[2] = 1.0f;
    trigger[3] = 1.0f;
    trigger[6] = 0.5f;
    trigger[8] = -1.0f;
    trigger[9] = 1.0f;

    gate->signal.generate(gate);

    const float expected[12] = {
        0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f
    };
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(gate->outputs.main),
        12);
}

void test_sig_dsp_ToggleGate_continuesAcrossBlocks(void) {
    struct sig_dsp_ToggleGate* gate = sig_dsp_ToggleGate_new(&allocator,
        context, NULL);
    gate->inputs.trigger = context->unity->outputs.main;
    gate->signal.generate(gate);

    gate->signal.generate(gate);

    testAssertBlockContainsValueOnly(1.0f, gate->outputs.main);
}

void test_sig_dsp_ToggleGate_unconnectedTriggerIsSilent(void) {
    struct sig_dsp_ToggleGate* gate = sig_dsp_ToggleGate_new(&allocator,
        context, NULL);

    gate->signal.generate(gate);

    testAssertBlockContainsValueOnly(0.0f, gate->outputs.main);
}

void generateAndAssertTriggerAt(size_t index, void* signal,
    float_array_ptr output) {
    float_array_ptr expected = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    FLOAT_ARRAY(expected)[index] = 1.0f;

    ((struct sig_Signal*) signal)->generate(signal);

    TEST_ASSERT_EQUAL_FLOAT_ARRAY(FLOAT_ARRAY(expected), FLOAT_ARRAY(output),
        audioSettings->blockSize);
}

struct sig_dsp_GatedTimer* newGatedTimerWithDuration(float duration) {
    struct sig_dsp_GatedTimer* timer = sig_dsp_GatedTimer_new(&allocator,
        context, NULL);
    timer->inputs.gate = sig_AudioBlock_newSilent(&allocator, audioSettings,
        NULL);
    timer->inputs.duration = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, duration / audioSettings->sampleRate, NULL);

    return timer;
}

void test_sig_dsp_GatedTimer_firesOncePerGate(void) {
    struct sig_dsp_GatedTimer* timer = newGatedTimerWithDuration(4.0f);
    sig_fillWithValue(timer->inputs.gate, 10, 1.0f);

    generateAndAssertTriggerAt(3, timer, timer->outputs.main);
}

void test_sig_dsp_GatedTimer_loops(void) {
    const float expected[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    struct sig_dsp_GatedTimer* timer = newGatedTimerWithDuration(4.0f);
    timer->inputs.gate = context->unity->outputs.main;
    timer->inputs.loop = context->unity->outputs.main;

    timer->signal.generate(timer);

    testAssertBlockRepeatsPattern(expected, timer->outputs.main);
}

void test_sig_dsp_GatedTimer_resetsWhenGateCloses(void) {
    struct sig_dsp_GatedTimer* timer = newGatedTimerWithDuration(4.0f);
    // The first gate closes before the timer has finished.
    const float gate[12] = {
        1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f
    };
    for (size_t i = 0; i < 12; i++) {
        FLOAT_ARRAY(timer->inputs.gate)[i] = gate[i];
    }

    timer->signal.generate(timer);

    const float expected[12] = {
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f
    };
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(timer->outputs.main),
        12);
}

void test_sig_dsp_GatedTimer_continuesAcrossBlocks(void) {
    struct sig_dsp_GatedTimer* timer = newGatedTimerWithDuration(
        (float) audioSettings->blockSize + 4.0f);
    timer->inputs.gate = context->unity->outputs.main;

    timer->signal.generate(timer);
    testAssertBlockContainsValueOnly(0.0f, timer->outputs.main);

    timer->signal.generate(timer);
    const float expected[5] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(timer->outputs.main),
        5);
}

void test_sig_dsp_GatedTimer_firesForEachOneSampleGate(void) {
    const float gate[4] = {1.0f, 0.0f, 1.0f, 0.0f};
    struct sig_dsp_GatedTimer* timer = newGatedTimerWithDuration(1.0f);
    timer->inputs.gate = newPatternBlock(gate);

    timer->signal.generate(timer);

    testAssertBlockRepeatsPattern(gate, timer->outputs.main);
}

void test_sig_dsp_GatedTimer_roundsDurationToNearestSample(void) {
    const float durations[3] = {7.0f, 7.25f, 7.75f};
    const size_t expectedIndices[3] = {6, 6, 7};

    for (size_t i = 0; i < 3; i++) {
        struct sig_dsp_GatedTimer* timer = newGatedTimerWithDuration(
            durations[i]);
        timer->inputs.gate = context->unity->outputs.main;

        generateAndAssertTriggerAt(expectedIndices[i], timer,
            timer->outputs.main);
    }
}

void test_sig_dsp_GatedTimer_unconnectedGateIsSilent(void) {
    struct sig_dsp_GatedTimer* timer = sig_dsp_GatedTimer_new(&allocator,
        context, NULL);

    timer->signal.generate(timer);

    testAssertBlockContainsValueOnly(0.0f, timer->outputs.main);
}

void test_sig_dsp_GatedTimer_unconnectedDurationFiresOncePerGate(void) {
    const float gate[4] = {1.0f, 1.0f, 1.0f, 0.0f};
    const float expected[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    struct sig_dsp_GatedTimer* timer = sig_dsp_GatedTimer_new(&allocator,
        context, NULL);
    timer->inputs.gate = newPatternBlock(gate);

    timer->signal.generate(timer);

    testAssertBlockRepeatsPattern(expected, timer->outputs.main);
}

void test_sig_dsp_TimedTriggerCounter_continuesAcrossBlocks(void) {
    struct sig_dsp_TimedTriggerCounter* counter =
        sig_dsp_TimedTriggerCounter_new(&allocator, context, NULL);
    counter->inputs.source = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    counter->inputs.duration = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, audioSettings->blockSize / audioSettings->sampleRate,
        NULL);
    counter->inputs.count = context->unity->outputs.main;

    FLOAT_ARRAY(counter->inputs.source)[4] = 1.0f;
    counter->signal.generate(counter);
    testAssertBlockContainsValueOnly(0.0f, counter->outputs.main);

    counter->inputs.source = context->silence->outputs.main;
    counter->signal.generate(counter);
    const float expected[5] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(counter->outputs.main), 5);
}

void test_sig_dsp_TimedTriggerCounter_countsTriggerRisingFromNegative(void) {
    struct sig_dsp_TimedTriggerCounter* counter =
        sig_dsp_TimedTriggerCounter_new(&allocator, context, NULL);
    counter->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, -1.0f, NULL);
    counter->inputs.duration = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 4.0f / audioSettings->sampleRate, NULL);
    counter->inputs.count = context->unity->outputs.main;

    FLOAT_ARRAY(counter->inputs.source)[1] = 1.0f;
    counter->signal.generate(counter);

    const float expected[6] = {0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(counter->outputs.main), 6);
}

void test_sig_dsp_TimedTriggerCounter_roundsDurationToNearestSample(void) {
    const float durations[3] = {7.0f, 7.25f, 7.75f};
    const size_t expectedIndices[3] = {6, 6, 7};

    for (size_t i = 0; i < 3; i++) {
        struct sig_dsp_TimedTriggerCounter* counter =
            sig_dsp_TimedTriggerCounter_new(&allocator, context, NULL);
        counter->inputs.source = sig_AudioBlock_newSilent(&allocator,
            audioSettings, NULL);
        FLOAT_ARRAY(counter->inputs.source)[0] = 1.0f;
        counter->inputs.duration = sig_AudioBlock_newWithValue(&allocator,
            audioSettings, durations[i] / audioSettings->sampleRate, NULL);
        counter->inputs.count = context->unity->outputs.main;

        generateAndAssertTriggerAt(expectedIndices[i], counter,
            counter->outputs.main);
    }
}

void test_sig_dsp_TimedTriggerCounter_unconnectedSourceIsSilent(void) {
    struct sig_dsp_TimedTriggerCounter* counter =
        sig_dsp_TimedTriggerCounter_new(&allocator, context, NULL);

    counter->signal.generate(counter);

    testAssertBlockContainsValueOnly(0.0f, counter->outputs.main);
}

void test_sig_dsp_TimedTriggerCounter_unconnectedDurationAndCount(void) {
    struct sig_dsp_TimedTriggerCounter* counter =
        sig_dsp_TimedTriggerCounter_new(&allocator, context, NULL);
    counter->inputs.source = context->unity->outputs.main;

    counter->signal.generate(counter);

    // No time is allowed and no triggers are required,
    // so the counter should fire immediately.
    TEST_ASSERT_EQUAL_FLOAT(1.0f, FLOAT_ARRAY(counter->outputs.main)[0]);
}

void test_sig_dsp_Accumulate(void) {
    // Only the first sample of each block is accumulated.
    const float source[4] = {0.5f, 10.0f, 10.0f, 10.0f};
    struct sig_dsp_Accumulate* accumulate = sig_dsp_Accumulate_new(&allocator,
        context, NULL);
    accumulate->inputs.source = newPatternBlock(source);

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(0.5f, accumulate->outputs.main);

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(1.0f, accumulate->outputs.main);
}

void test_sig_dsp_Accumulate_startsAtAccumulatorStart(void) {
    struct sig_dsp_Accumulate* accumulate = sig_dsp_Accumulate_new(&allocator,
        context, NULL);
    accumulate->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    accumulate->parameters.accumulatorStart = 0.25f;

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(0.75f, accumulate->outputs.main);

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(1.25f, accumulate->outputs.main);
}

void test_sig_dsp_Accumulate_resets(void) {
    struct sig_dsp_Accumulate* accumulate = sig_dsp_Accumulate_new(&allocator,
        context, NULL);
    accumulate->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    accumulate->parameters.accumulatorStart = 1.0f;
    accumulate->signal.generate(accumulate);

    accumulate->inputs.reset = context->unity->outputs.main;
    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(1.0f, accumulate->outputs.main);

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(1.5f, accumulate->outputs.main);
}

void test_sig_dsp_Accumulate_wraps(void) {
    struct sig_dsp_Accumulate* accumulate = sig_dsp_Accumulate_new(&allocator,
        context, NULL);
    accumulate->parameters.accumulatorStart = 1.0f;
    accumulate->parameters.wrap = 1.0f;
    accumulate->parameters.maxValue = 2.0f;

    accumulate->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.75f, NULL);
    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(1.75f, accumulate->outputs.main);
    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(1.0f, accumulate->outputs.main);

    accumulate->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, -0.75f, NULL);
    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(2.0f, accumulate->outputs.main);
}

void test_sig_dsp_Accumulate_new_wrapsBetweenZeroAndOne(void) {
    struct sig_dsp_Accumulate* accumulate = sig_dsp_Accumulate_new(&allocator,
        context, NULL);
    accumulate->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.75f, NULL);
    accumulate->parameters.wrap = 1.0f;

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(0.75f, accumulate->outputs.main);

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(0.0f, accumulate->outputs.main);
}

void test_sig_dsp_Accumulate_unconnectedInputsAreSilent(void) {
    struct sig_dsp_Accumulate* accumulate = sig_dsp_Accumulate_new(&allocator,
        context, NULL);

    accumulate->signal.generate(accumulate);

    testAssertBlockContainsValueOnly(0.0f, accumulate->outputs.main);
}

void test_sig_dsp_DCBlock_stepResponse(void) {
    struct sig_dsp_DCBlock* dcBlock = sig_dsp_DCBlock_new(&allocator, context,
        NULL);
    dcBlock->inputs.source = context->unity->outputs.main;

    // At the default frequency of 2 Hz,
    // the output falls to 37 percent of the source in 80 ms.
    generateAndAssertLastSample(0.366f, 80, dcBlock, dcBlock->outputs.main);
}

void test_sig_dsp_DCBlock_changesFrequency(void) {
    struct sig_dsp_DCBlock* dcBlock = sig_dsp_DCBlock_new(&allocator, context,
        NULL);
    dcBlock->signal.generate(dcBlock);

    dcBlock->inputs.source = context->unity->outputs.main;
    dcBlock->parameters.frequency = 20.0f;

    // The output falls ten times faster than it does at 2 Hz.
    generateAndAssertLastSample(0.3664f, 8, dcBlock, dcBlock->outputs.main);
}

void test_sig_dsp_DCBlock_unconnectedSourceIsSilent(void) {
    struct sig_dsp_DCBlock* dcBlock = sig_dsp_DCBlock_new(&allocator, context,
        NULL);

    dcBlock->signal.generate(dcBlock);

    testAssertBlockContainsValueOnly(0.0f, dcBlock->outputs.main);
}

void test_sig_dsp_NoiseGate(void) {
    const float source[4] = {0.5f, 0.25f, 0.75f, 1.0f};
    const float threshold[4] = {0.5f, 0.5f, 0.25f, 2.0f};
    const float expected[4] = {0.5f, 0.0f, 0.75f, 0.0f};
    struct sig_dsp_NoiseGate* noiseGate = sig_dsp_NoiseGate_new(&allocator,
        context, NULL);
    noiseGate->inputs.source = newPatternBlock(source);
    noiseGate->inputs.threshold = newPatternBlock(threshold);

    noiseGate->signal.generate(noiseGate);

    testAssertBlockRepeatsPattern(expected, noiseGate->outputs.main);
}

void test_sig_dsp_NoiseGate_comparesMagnitude(void) {
    const float source[4] = {0.5f, -0.5f, 0.25f, -0.25f};
    const float expected[4] = {0.5f, -0.5f, 0.0f, 0.0f};
    struct sig_dsp_NoiseGate* noiseGate = sig_dsp_NoiseGate_new(&allocator,
        context, NULL);
    noiseGate->inputs.source = newPatternBlock(source);
    noiseGate->inputs.threshold = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.4f, NULL);

    noiseGate->signal.generate(noiseGate);

    testAssertBlockRepeatsPattern(expected, noiseGate->outputs.main);
}

void test_sig_dsp_NoiseGate_changesScaleAndOffset(void) {
    const float source[4] = {0.5f, 0.25f, 0.75f, 1.0f};
    const float expected[4] = {2.0f, 0.0f, 2.5f, 3.0f};
    struct sig_dsp_NoiseGate* noiseGate = sig_dsp_NoiseGate_new(&allocator,
        context, NULL);
    noiseGate->inputs.source = newPatternBlock(source);
    noiseGate->inputs.threshold = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    noiseGate->signal.generate(noiseGate);

    noiseGate->parameters.scale = 2.0f;
    noiseGate->parameters.offset = 1.0f;
    noiseGate->signal.generate(noiseGate);

    testAssertBlockRepeatsPattern(expected, noiseGate->outputs.main);
}

void test_sig_dsp_NoiseGate_unconnectedSourceIsSilent(void) {
    struct sig_dsp_NoiseGate* noiseGate = sig_dsp_NoiseGate_new(&allocator,
        context, NULL);

    noiseGate->signal.generate(noiseGate);

    testAssertBlockContainsValueOnly(0.0f, noiseGate->outputs.main);
}

void test_sig_dsp_SoftClip_new_compressesAboveDefaultThreshold(void) {
    const float source[4] = {0.8f, 0.9f, -0.8f, -0.9f};
    struct sig_dsp_SoftClip* softClip = sig_dsp_SoftClip_new(&allocator,
        context, NULL);
    softClip->inputs.source = newPatternBlock(source);

    softClip->signal.generate(softClip);

    float* out = FLOAT_ARRAY(softClip->outputs.main);
    TEST_ASSERT_EQUAL_FLOAT(0.8f, out[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0005f, 0.8932f, out[1]);
    TEST_ASSERT_EQUAL_FLOAT(-0.8f, out[2]);
    TEST_ASSERT_FLOAT_WITHIN(0.0005f, -0.8932f, out[3]);
}

void test_sig_dsp_SoftClip_changesThreshold(void) {
    struct sig_dsp_SoftClip* softClip = sig_dsp_SoftClip_new(&allocator,
        context, NULL);
    softClip->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.75f, NULL);
    softClip->signal.generate(softClip);
    testAssertBlockContainsValueOnly(0.75f, softClip->outputs.main);

    softClip->parameters.threshold = 0.5f;
    softClip->signal.generate(softClip);

    TEST_ASSERT_FLOAT_WITHIN(0.002f, 0.731f,
        FLOAT_ARRAY(softClip->outputs.main)[0]);
}

void test_sig_dsp_SoftClip_unconnectedSourceIsSilent(void) {
    struct sig_dsp_SoftClip* softClip = sig_dsp_SoftClip_new(&allocator,
        context, NULL);

    softClip->signal.generate(softClip);

    testAssertBlockContainsValueOnly(0.0f, softClip->outputs.main);
}

float_array_ptr newPulseBlock(size_t period, float value) {
    float_array_ptr block = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    for (size_t i = 0; i < audioSettings->blockSize; i += period) {
        FLOAT_ARRAY(block)[i] = value;
    }

    return block;
}

void test_sig_dsp_ClockDetector_detectsFromSecondPulse(void) {
    struct sig_dsp_ClockDetector* detector = sig_dsp_ClockDetector_new(
        &allocator, context, NULL);
    detector->inputs.source = newPulseBlock(24, 1.0f);

    detector->signal.generate(detector);

    testAssertBufferContainsValueOnly(&allocator, 0.0f,
        detector->outputs.main, 24);
    testAssertBufferContainsValueOnly(&allocator, 0.0f,
        detector->outputs.bpm, 24);
    testAssertBufferContainsValueOnly(&allocator, 2000.0f,
        &FLOAT_ARRAY(detector->outputs.main)[24], 24);
    testAssertBufferContainsValueOnly(&allocator, 120000.0f,
        &FLOAT_ARRAY(detector->outputs.bpm)[24], 24);
}

void test_sig_dsp_ClockDetector_new_ignoresPulsesBelowThreshold(void) {
    struct sig_dsp_ClockDetector* detector = sig_dsp_ClockDetector_new(
        &allocator, context, NULL);

    detector->inputs.source = newPulseBlock(24, 0.039f);
    detector->signal.generate(detector);
    testAssertBlockContainsValueOnly(0.0f, detector->outputs.main);

    detector->inputs.source = newPulseBlock(24, 0.04f);
    generateAndAssertLastSample(2000.0f, 1, detector, detector->outputs.main);
}

void test_sig_dsp_ClockDetector_changesThreshold(void) {
    struct sig_dsp_ClockDetector* detector = sig_dsp_ClockDetector_new(
        &allocator, context, NULL);
    detector->inputs.source = newPulseBlock(24, 0.03f);
    detector->signal.generate(detector);

    detector->parameters.threshold = 0.02f;

    generateAndAssertLastSample(2000.0f, 1, detector, detector->outputs.main);
}

void test_sig_dsp_ClockDetector_unconnectedSourceIsSilent(void) {
    struct sig_dsp_ClockDetector* detector = sig_dsp_ClockDetector_new(
        &allocator, context, NULL);

    detector->signal.generate(detector);

    testAssertBlockContainsValueOnly(0.0f, detector->outputs.main);
    testAssertBlockContainsValueOnly(0.0f, detector->outputs.bpm);
}

void generateAndAssertPulses(size_t expectedNumPulses,
    size_t expectedNumHighSamples, void* signal, float_array_ptr output) {
    ((struct sig_Signal*) signal)->generate(signal);

    const size_t blockSize = audioSettings->blockSize;
    size_t numPulses = 0;
    size_t numHighSamples = 0;
    float previous = FLOAT_ARRAY(output)[blockSize - 1];
    for (size_t i = 0; i < blockSize; i++) {
        float sample = FLOAT_ARRAY(output)[i];
        TEST_ASSERT_TRUE(sample == 0.0f || sample == 1.0f);
        numPulses += sample > previous ? 1 : 0;
        numHighSamples += sample > 0.0f ? 1 : 0;
        previous = sample;
    }

    TEST_ASSERT_EQUAL_size_t(expectedNumPulses, numPulses);
    TEST_ASSERT_EQUAL_size_t(expectedNumHighSamples, numHighSamples);
}

struct sig_dsp_ClockSource* newTappedClockSource(const size_t* taps,
    size_t numTaps) {
    struct sig_dsp_ClockSource* clock = sig_dsp_ClockSource_new(&allocator,
        context, NULL);
    clock->inputs.tap = sig_AudioBlock_newSilent(&allocator, audioSettings,
        NULL);
    for (size_t i = 0; i < numTaps; i++) {
        FLOAT_ARRAY(clock->inputs.tap)[taps[i]] = 1.0f;
    }

    clock->signal.generate(clock);
    clock->inputs.tap = context->silence->outputs.main;

    return clock;
}

void test_sig_dsp_ClockSource_outputsPulses(void) {
    const float pulse[4] = {0.5f, 2.0f, 0.0f, -1.0f};
    const float expected[4] = {1.0f, 1.0f, 0.0f, 0.0f};
    struct sig_dsp_ClockSource* clock = sig_dsp_ClockSource_new(&allocator,
        context, NULL);
    clock->inputs.pulse = newPatternBlock(pulse);

    clock->signal.generate(clock);

    testAssertBlockRepeatsPattern(expected, clock->outputs.main);
}

void test_sig_dsp_ClockSource_outputsTappedTempo(void) {
    const size_t taps[2] = {0, 8};
    struct sig_dsp_ClockSource* clock = newTappedClockSource(taps, 2);

    // There is a pulse every eight samples,
    // and each is a quarter of that length.
    generateAndAssertPulses(6, 12, clock, clock->outputs.main);
}

void test_sig_dsp_ClockSource_tappedPulsesStartOnBeat(void) {
    const size_t taps[2] = {0, 8};
    struct sig_dsp_ClockSource* clock = newTappedClockSource(taps, 2);

    // The first pulse starts with the second tap.
    const float expected[24] = {
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    };
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(clock->outputs.main),
        24);
}

void test_sig_dsp_ClockSource_oneTapIsSilent(void) {
    const size_t taps[1] = {0};
    struct sig_dsp_ClockSource* clock = newTappedClockSource(taps, 1);
    testAssertBlockContainsValueOnly(0.0f, clock->outputs.main);

    clock->signal.generate(clock);

    testAssertBlockContainsValueOnly(0.0f, clock->outputs.main);
}

void test_sig_dsp_ClockSource_averagesThirdTap(void) {
    const size_t taps[3] = {0, 10, 24};
    struct sig_dsp_ClockSource* clock = newTappedClockSource(taps, 3);

    generateAndAssertPulses(4, 12, clock, clock->outputs.main);
}

void test_sig_dsp_ClockSource_thirdTapDoesNotRepeatPulse(void) {
    const size_t taps[2] = {0, 39};
    struct sig_dsp_ClockSource* clock = newTappedClockSource(taps, 2);
    float_array_ptr tap = sig_AudioBlock_newSilent(&allocator, audioSettings,
        NULL);
    clock->inputs.tap = tap;

    // The third tap comes just after a pulse has ended, and slows the tempo.
    FLOAT_ARRAY(tap)[40] = 1.0f;
    clock->signal.generate(clock);

    float_array_ptr expected = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    sig_fillWithValue(&FLOAT_ARRAY(expected)[30], 9, 1.0f);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(FLOAT_ARRAY(expected),
        FLOAT_ARRAY(clock->outputs.main), audioSettings->blockSize);
}

void test_sig_dsp_ClockSource_ignoresLateThirdTap(void) {
    // The third tap comes more than one and a half beats after the second.
    const size_t taps[3] = {0, 8, 32};
    struct sig_dsp_ClockSource* clock = newTappedClockSource(taps, 3);

    generateAndAssertPulses(6, 12, clock, clock->outputs.main);
}

void test_sig_dsp_ClockSource_pulseReplacesTappedTempo(void) {
    const size_t taps[2] = {0, 8};
    struct sig_dsp_ClockSource* clock = newTappedClockSource(taps, 2);

    clock->inputs.pulse = newPulseBlock(audioSettings->blockSize, 1.0f);

    generateAndAssertTriggerAt(0, clock, clock->outputs.main);
}

void test_sig_dsp_ClockSource_new_ignoresPulsesBelowThreshold(void) {
    struct sig_dsp_ClockSource* clock = sig_dsp_ClockSource_new(&allocator,
        context, NULL);

    clock->inputs.pulse = newPulseBlock(24, 0.039f);
    clock->signal.generate(clock);
    testAssertBlockContainsValueOnly(0.0f, clock->outputs.main);

    clock->inputs.pulse = newPulseBlock(24, 0.04f);
    generateAndAssertPulses(2, 2, clock, clock->outputs.main);
}

void test_sig_dsp_ClockSource_changesThreshold(void) {
    struct sig_dsp_ClockSource* clock = sig_dsp_ClockSource_new(&allocator,
        context, NULL);
    clock->inputs.pulse = newPulseBlock(24, 0.03f);
    clock->signal.generate(clock);

    clock->parameters.threshold = 0.02f;

    generateAndAssertPulses(2, 2, clock, clock->outputs.main);
}

void test_sig_dsp_ClockSource_unconnectedInputsAreSilent(void) {
    struct sig_dsp_ClockSource* clock = sig_dsp_ClockSource_new(&allocator,
        context, NULL);

    clock->signal.generate(clock);

    testAssertBlockContainsValueOnly(0.0f, clock->outputs.main);
}

void test_sig_dsp_ClockPhasor_new_ignoresPulsesBelowThreshold(void) {
    struct sig_dsp_ClockPhasor* phasor = sig_dsp_ClockPhasor_new(&allocator,
        context, NULL);

    phasor->inputs.pulse = newPulseBlock(8, 0.039f);
    phasor->signal.generate(phasor);
    testAssertBlockContainsValueOnly(0.0f, phasor->outputs.main);

    // The block ends seven eighths of the way through a cycle.
    phasor->inputs.pulse = newPulseBlock(8, 0.04f);
    generateAndAssertLastSample(0.875f, 1, phasor, phasor->outputs.main);
}

void test_sig_dsp_ClockPhasor_changesThreshold(void) {
    struct sig_dsp_ClockPhasor* phasor = sig_dsp_ClockPhasor_new(&allocator,
        context, NULL);
    phasor->inputs.pulse = newPulseBlock(8, 0.03f);
    phasor->signal.generate(phasor);

    phasor->parameters.threshold = 0.02f;

    generateAndAssertLastSample(0.875f, 1, phasor, phasor->outputs.main);
}

void test_sig_dsp_ClockPhasor_unconnectedPulseIsSilent(void) {
    struct sig_dsp_ClockPhasor* phasor = sig_dsp_ClockPhasor_new(&allocator,
        context, NULL);

    phasor->signal.generate(phasor);

    testAssertBlockContainsValueOnly(0.0f, phasor->outputs.main);
}

void test_sig_dsp_Calibrator_new_doesNotChangeSource(void) {
    const float source[4] = {-0.5f, 0.5f, 3.25f, 5.0f};
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);
    calibrator->inputs.source = newPatternBlock(source);

    calibrator->signal.generate(calibrator);

    testAssertBlockRepeatsPattern(source, calibrator->outputs.main);
}

void recordCalibrationBlock(struct sig_dsp_Calibrator* calibrator,
    float_array_ptr source) {
    calibrator->inputs.source = source;
    calibrator->inputs.gate = context->unity->outputs.main;
    calibrator->signal.generate(calibrator);
    calibrator->inputs.gate = context->silence->outputs.main;
    calibrator->signal.generate(calibrator);
}

// Records the values for 0, 1, 2, 3, 4, and 4.75 volts.
void recordCalibration(struct sig_dsp_Calibrator* calibrator,
    const float values[6]) {
    for (size_t i = 0; i < 6; i++) {
        recordCalibrationBlock(calibrator, sig_AudioBlock_newWithValue(
            &allocator, audioSettings, values[i], NULL));
    }
}

void generateAndAssertCalibratedValues(const float expected[4],
    struct sig_dsp_Calibrator* calibrator, const float source[4]) {
    calibrator->inputs.source = newPatternBlock(source);
    calibrator->signal.generate(calibrator);

    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, expected[i],
            FLOAT_ARRAY(calibrator->outputs.main)[i]);
    }
}

void recordAndAssertCalibration(struct sig_dsp_Calibrator* calibrator) {
    const float recorded[6] = {0.1f, 1.2f, 2.0f, 2.9f, 4.1f, 4.9f};
    recordCalibration(calibrator, recorded);

    // Two of these values are halfway between recorded values.
    const float source[4] = {0.1f, 0.65f, 2.45f, 4.9f};
    const float expected[4] = {0.0f, 0.5f, 2.5f, 4.75f};
    generateAndAssertCalibratedValues(expected, calibrator, source);
}

void test_sig_dsp_Calibrator_calibratesSource(void) {
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);

    recordAndAssertCalibration(calibrator);
}

void test_sig_dsp_Calibrator_replacesPreviousCalibration(void) {
    // Some of these values are lower than the new ones, and some are higher.
    const float previous[6] = {-1.0f, 0.0f, 1.0f, 4.0f, 5.0f, 5.75f};
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);
    recordCalibration(calibrator, previous);

    recordAndAssertCalibration(calibrator);
}

void test_sig_dsp_Calibrator_ignoresHighestAndLowestValues(void) {
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);
    float_array_ptr source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.1f, NULL);
    FLOAT_ARRAY(source)[10] = -3.0f;
    FLOAT_ARRAY(source)[20] = 5.0f;

    recordCalibrationBlock(calibrator, source);

    // The other values were all 0.1, which is now 0 volts.
    generateAndAssertLastSample(0.0f, 1, calibrator,
        calibrator->outputs.main);
}

void test_sig_dsp_Calibrator_averagesShortRecordings(void) {
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);
    calibrator->inputs.source = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    calibrator->inputs.gate = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    float* source = FLOAT_ARRAY(calibrator->inputs.source);
    float* gate = FLOAT_ARRAY(calibrator->inputs.gate);
    // The recording for 0 volts is one sample long.
    source[0] = 0.1f;
    gate[0] = 1.0f;
    // The recording for 1 volt is two samples long, and averages 1.2.
    source[2] = 1.1f;
    source[3] = 1.3f;
    gate[2] = 1.0f;
    gate[3] = 1.0f;
    calibrator->signal.generate(calibrator);
    calibrator->inputs.gate = context->silence->outputs.main;

    const float recorded[4] = {0.1f, 0.65f, 1.2f, 1.2f};
    const float expected[4] = {0.0f, 0.5f, 1.0f, 1.0f};
    generateAndAssertCalibratedValues(expected, calibrator, recorded);
}

void test_sig_dsp_Calibrator_extendsReadingsOutsideRecordedRange(void) {
    // An input whose gain is 1% too low.
    const float recorded[6] = {0.0f, 0.99f, 1.98f, 2.97f, 3.96f, 4.7025f};
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);
    recordCalibration(calibrator, recorded);

    const float source[4] = {-4.95f, -2.97f, -0.99f, 4.95f};
    const float expected[4] = {-5.0f, -3.0f, -1.0f, 5.0f};
    generateAndAssertCalibratedValues(expected, calibrator, source);
}

void test_sig_dsp_Calibrator_offsetsSourceOutsideEqualReadings(void) {
    const float recorded[6] = {1.0f, 1.0f, 2.0f, 3.0f, 4.0f, 4.0f};
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);
    recordCalibration(calibrator, recorded);

    const float source[4] = {0.9f, 1.5f, 3.5f, 4.5f};
    const float expected[4] = {-0.1f, 1.5f, 3.5f, 5.25f};
    generateAndAssertCalibratedValues(expected, calibrator, source);
}

void test_sig_dsp_Calibrator_unconnectedSourceIsSilent(void) {
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);

    calibrator->signal.generate(calibrator);

    testAssertBlockContainsValueOnly(0.0f, calibrator->outputs.main);
}

void test_sig_dsp_Abs_spec(void) {
    struct sig_dsp_Abs* abs = sig_dsp_Abs_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(-6.0f, abs, "source");

    abs->signal.generate(abs);

    testAssertBlockContainsValueOnly(6.0f, abs->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.abs", sig_dsp_Abs_spec.name);
}

void test_sig_dsp_Clamp_spec(void) {
    struct sig_dsp_Clamp* clamp = sig_dsp_Clamp_new(&allocator, context, NULL);
    struct sig_test_Amplifier* source = newAmplifier();
    connectAndAssertSuccess(source, "main", clamp, "source");
    setAndAssertSuccess(clamp, "min", -1.0f);
    setAndAssertSuccess(clamp, "max", 2.0f);

    FLOAT_ARRAY(source->outputs.main)[0] = -3.0f;
    FLOAT_ARRAY(source->outputs.main)[1] = 0.5f;
    FLOAT_ARRAY(source->outputs.main)[2] = 3.0f;
    clamp->signal.generate(clamp);

    float expected[3] = {-1.0f, 0.5f, 2.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(clamp->outputs.main),
        3);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.clamp", sig_dsp_Clamp_spec.name);
}

float_array_ptr newRampBlock(float start) {
    float_array_ptr block = sig_AudioBlock_new(&allocator, audioSettings, NULL);
    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        FLOAT_ARRAY(block)[i] = start + (float) i;
    }

    return block;
}

struct sig_dsp_Delay* newDelayTap(size_t delayLineLength, float delay) {
    struct sig_dsp_Delay* delayTap = sig_dsp_DelayTap_new(&allocator, context,
        NULL);
    delayTap->delayLine = sig_DelayLine_new(&allocator, delayLineLength, NULL);
    delayTap->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 5.0f, NULL);
    delayTap->inputs.delayTime = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, delay / audioSettings->sampleRate, NULL);

    return delayTap;
}

void test_sig_dsp_DelayTap_outputsSourceWithoutDelay(void) {
    struct sig_dsp_Delay* delayTap = newDelayTap(96, 0.0f);

    delayTap->signal.generate(delayTap);

    testAssertBlockContainsValueOnly(5.0f, delayTap->outputs.main);
}

void test_sig_dsp_DelayTap_doesNotWriteToDelayLine(void) {
    struct sig_dsp_Delay* delayTap = newDelayTap(96, 48.0f);

    delayTap->signal.generate(delayTap);
    delayTap->signal.generate(delayTap);

    testAssertBlockContainsValueOnly(0.0f, delayTap->outputs.main);
}

void generateDelayTapOfRamp(struct sig_dsp_Delay* delayTap, size_t numBlocks) {
    struct sig_dsp_DelayWrite* delayWrite = sig_dsp_DelayWrite_new(&allocator,
        context, NULL);
    delayWrite->delayLine = delayTap->delayLine;

    for (size_t i = 0; i < numBlocks; i++) {
        delayWrite->inputs.source = newRampBlock(
            (float) (i * audioSettings->blockSize) + 1.0f);
        delayTap->signal.generate(delayTap);
        delayWrite->signal.generate(delayWrite);
    }
}

void testAssertBlockIsRamp(float start, float_array_ptr actual) {
    for (size_t i = 0; i < audioSettings->blockSize; i++) {
        TEST_ASSERT_FLOAT_WITHIN(0.001f, start + (float) i,
            FLOAT_ARRAY(actual)[i]);
    }
}

void test_sig_dsp_DelayTap_delaysWholeBlock(void) {
    struct sig_dsp_Delay* delayTap = newDelayTap(192, 96.0f);

    generateDelayTapOfRamp(delayTap, 3);

    testAssertBlockIsRamp(1.0f, delayTap->outputs.main);
}

void test_sig_dsp_DelayTap_limitsDelayToDelayLine(void) {
    struct sig_dsp_Delay* delayTap = newDelayTap(96, 960.0f);

    generateDelayTapOfRamp(delayTap, 3);

    // The longest delay is one sample shorter than the delay line.
    testAssertBlockIsRamp(2.0f, delayTap->outputs.main);
}

void test_sig_dsp_DelayTap_repeatsNewestSampleForShortDelays(void) {
    struct sig_dsp_Delay* delayTap = newDelayTap(192, 1.0f);

    generateDelayTapOfRamp(delayTap, 2);

    // The first block's last sample is the newest in the second block.
    testAssertBlockContainsValueOnly(48.0f, delayTap->outputs.main);
}

struct sig_dsp_Allpass* newAllpass(float g) {
    struct sig_dsp_Allpass* allpass = sig_dsp_Allpass_new(&allocator, context,
        NULL);
    allpass->parameters.maxDelayTime = 10.0f / audioSettings->sampleRate;
    sig_Signal_prepare(allpass, context, NULL);
    allpass->inputs.delayTime = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f / audioSettings->sampleRate, NULL);
    allpass->inputs.g = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        g, NULL);

    return allpass;
}

void generateAndAssertAllpassImpulseResponse(struct sig_dsp_Allpass* allpass,
    const float expected[4]) {
    allpass->inputs.source = newPulseBlock(audioSettings->blockSize, 1.0f);

    allpass->signal.generate(allpass);

    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT_FLOAT_WITHIN(0.0001f, expected[i],
            FLOAT_ARRAY(allpass->outputs.main)[i * 10]);
    }
}

void test_sig_dsp_Allpass_impulseResponse(void) {
    const float expected[4] = {-0.7f, 0.51f, 0.357f, 0.2499f};
    generateAndAssertAllpassImpulseResponse(newAllpass(0.7f), expected);
}

void test_sig_dsp_Allpass_impulseResponseWithNegativeGain(void) {
    const float expected[4] = {0.7f, 0.51f, -0.357f, 0.2499f};
    generateAndAssertAllpassImpulseResponse(newAllpass(-0.7f), expected);
}

void test_sig_dsp_Allpass_outputsSourceWithoutGain(void) {
    const float expected[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    generateAndAssertAllpassImpulseResponse(newAllpass(0.0f), expected);
}

struct sig_dsp_Comb* newComb(float feedbackGain, float lpfCoefficient) {
    struct sig_dsp_Comb* comb = sig_dsp_Comb_new(&allocator, context, NULL);
    comb->parameters.maxDelayTime = 10.0f / audioSettings->sampleRate;
    sig_Signal_prepare(comb, context, NULL);
    comb->inputs.delayTime = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f / audioSettings->sampleRate, NULL);
    comb->inputs.feedbackGain = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, feedbackGain, NULL);
    comb->inputs.lpfCoefficient = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, lpfCoefficient, NULL);

    return comb;
}

void generateAndAssertCombImpulseResponse(struct sig_dsp_Comb* comb,
    const float expected[25]) {
    comb->inputs.source = newPulseBlock(audioSettings->blockSize, 1.0f);

    comb->signal.generate(comb);

    for (size_t i = 0; i < 25; i++) {
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(0.0001f, expected[i],
            FLOAT_ARRAY(comb->outputs.main)[i],
            "The impulse response should have the expected echoes.");
    }
}

void test_sig_dsp_Comb_impulseResponse(void) {
    const float expected[25] = {[10] = 1.0f, [20] = 0.5f};
    generateAndAssertCombImpulseResponse(newComb(0.5f, 0.0f), expected);
}

void test_sig_dsp_Comb_filtersOnlyFeedback(void) {
    // The first echo is unfiltered, and the filter smears the second.
    const float expected[25] = {
        [10] = 1.0f,
        [20] = 0.4f, [21] = 0.2f, [22] = 0.1f, [23] = 0.05f, [24] = 0.025f
    };
    generateAndAssertCombImpulseResponse(newComb(0.8f, 0.5f), expected);
}

void test_sig_dsp_Comb_filterKeepsLevelOfConstantSource(void) {
    struct sig_dsp_Comb* comb = newComb(0.5f, 0.5f);
    comb->inputs.source = context->unity->outputs.main;

    for (size_t i = 0; i < 20; i++) {
        comb->signal.generate(comb);
    }

    // A feedback gain of 0.5 doubles a constant source, as it does with no
    // filter: 1 + 0.5 + 0.25 + ...
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 2.0f,
        FLOAT_ARRAY(comb->outputs.main)[0]);
}

// A full scale signal at 0 Hz.
const float lowestFrequency[4] = {1.0f, 1.0f, 1.0f, 1.0f};

// A full scale signal at half the sample rate, ending on a positive sample.
const float highestFrequency[4] = {-1.0f, 1.0f, -1.0f, 1.0f};

struct sig_dsp_TiltEQ* newTiltEQ(float gain) {
    struct sig_dsp_TiltEQ* eq = sig_dsp_TiltEQ_new(&allocator, context, NULL);
    eq->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 20.0f, NULL);
    eq->inputs.gain = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        gain, NULL);

    return eq;
}

void generateAndAssertTiltEQLevel(float expected, float gain,
    const float source[4]) {
    struct sig_dsp_TiltEQ* eq = newTiltEQ(gain);
    eq->inputs.source = newPatternBlock(source);
    for (size_t i = 0; i < 200; i++) {
        eq->signal.generate(eq);
    }

    TEST_ASSERT_FLOAT_WITHIN(0.003f, expected,
        FLOAT_ARRAY(eq->outputs.main)[audioSettings->blockSize - 1]);
}

void test_sig_dsp_Value_writesOutputAfterReset(void) {
    struct sig_dsp_Value* value = sig_dsp_Value_new(&allocator, context, NULL);
    value->signal.generate(value);
    sig_fillWithSilence(value->outputs.main, audioSettings->blockSize);

    sig_dsp_Value_reset(value, context);
    value->signal.generate(value);

    testAssertBlockContainsValueOnly(1.0f, value->outputs.main);
}

void test_sig_dsp_LFTriangle(void) {
    struct sig_dsp_Oscillator* triangle = sig_dsp_LFTriangle_new(&allocator,
        context, NULL);
    createOscInputs(&allocator, triangle, 1000.0f, 0.0f, 1.0f, 0.0f);

    triangle->signal.generate(triangle);

    // Each cycle is 48 samples long.
    float_array_ptr out = triangle->outputs.main;
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.0f, FLOAT_ARRAY(out)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.5f, FLOAT_ARRAY(out)[6]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, FLOAT_ARRAY(out)[12]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -1.0f, FLOAT_ARRAY(out)[24]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, FLOAT_ARRAY(out)[36]);
}

void test_sig_dsp_LFTriangle_continuesAcrossBlocks(void) {
    struct sig_dsp_Oscillator* triangle = sig_dsp_LFTriangle_new(&allocator,
        context, NULL);
    createOscInputs(&allocator, triangle, 500.0f, 0.0f, 1.0f, 0.0f);

    // Each block contains half of a cycle.
    triangle->signal.generate(triangle);
    triangle->signal.generate(triangle);

    float_array_ptr out = triangle->outputs.main;
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -1.0f, FLOAT_ARRAY(out)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, FLOAT_ARRAY(out)[24]);
}

void generateAndAssertEOC(size_t samplesPerCycle, void* signal,
    float_array_ptr eoc) {
    const size_t blockSize = audioSettings->blockSize;

    for (size_t block = 0; block < 4; block++) {
        ((struct sig_Signal*) signal)->generate(signal);
        for (size_t i = 0; i < blockSize; i++) {
            size_t sample = block * blockSize + i;
            bool startsCycle = sample > 0 && sample % samplesPerCycle == 0;
            TEST_ASSERT_EQUAL_FLOAT_MESSAGE(startsCycle ? 1.0f : 0.0f,
                FLOAT_ARRAY(eoc)[i], startsCycle ? "Start" : "Within");
        }
    }
}

void test_sig_osc_Oscillator_accumulatePhase_reportsEndOfCycle(void) {
    uint32_t phase = 0;
    const float forward[5] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    for (size_t i = 0; i < 5; i++) {
        TEST_ASSERT_EQUAL_FLOAT(forward[i],
            sig_osc_Oscillator_accumulatePhase(&phase, 12000.0f, 48000.0f));
    }

    // The phase is a quarter of the way through its cycle.
    const float backward[6] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    for (size_t i = 0; i < 6; i++) {
        TEST_ASSERT_EQUAL_FLOAT(backward[i],
            sig_osc_Oscillator_accumulatePhase(&phase, -12000.0f, 48000.0f));
    }
}

void test_sig_osc_Oscillator_accumulatePhase_reportsPassingZero(void) {
    // The phase steps over zero without landing on it.
    uint32_t phase = 0;
    const float forward[4] = {0.0f, 0.0f, 1.0f, 0.0f};
    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT_EQUAL_FLOAT(forward[i],
            sig_osc_Oscillator_accumulatePhase(&phase, 18000.0f, 48000.0f));
    }

    const float backward[3] = {0.0f, 1.0f, 0.0f};
    for (size_t i = 0; i < 3; i++) {
        TEST_ASSERT_EQUAL_FLOAT(backward[i],
            sig_osc_Oscillator_accumulatePhase(&phase, -18000.0f, 48000.0f));
    }
}

void test_sig_osc_Oscillator_accumulatePhase_isSilentWhenStopped(void) {
    uint32_t phase = 0;
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_osc_Oscillator_accumulatePhase(&phase, 0.0f, 48000.0f));

    sig_osc_Oscillator_accumulatePhase(&phase, 12000.0f, 48000.0f);
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_osc_Oscillator_accumulatePhase(&phase, 0.0f, 48000.0f));
}

void test_sig_dsp_SineOscillator_eoc(void) {
    struct sig_dsp_Oscillator* osc = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1500.0f, NULL);
    generateAndAssertEOC(32, osc, osc->outputs.eoc);
}

void test_sig_dsp_SineOscillator_eoc_runningBackward(void) {
    struct sig_dsp_Oscillator* osc = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, -1500.0f, NULL);
    generateAndAssertEOC(32, osc, osc->outputs.eoc);
}

void test_sig_dsp_SineOscillator_eoc_ignoresPhaseOffset(void) {
    const float phaseOffset[4] = {-2.5f, 0.9f, 0.0f, 1.75f};
    struct sig_dsp_Oscillator* osc = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1500.0f, NULL);
    osc->inputs.phaseOffset = newPatternBlock(phaseOffset);
    generateAndAssertEOC(32, osc, osc->outputs.eoc);
}

void generateAndAssertCyclesPerSecond(size_t expected, void* signal,
    float_array_ptr eoc) {
    // The last cycle ends on the first sample of the next second.
    const size_t numBlocks = (size_t) audioSettings->sampleRate /
        audioSettings->blockSize + 1;
    size_t numCycles = 0;

    for (size_t block = 0; block < numBlocks; block++) {
        ((struct sig_Signal*) signal)->generate(signal);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            numCycles += FLOAT_ARRAY(eoc)[i] > 0.0f;
        }
    }

    TEST_ASSERT_EQUAL_size_t(expected, numCycles);
}

void test_sig_dsp_SineOscillator_new_playsConcertA(void) {
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    generateAndAssertCyclesPerSecond(440, sine, sine->outputs.eoc);
}

void test_sig_dsp_LFTriangle_eoc(void) {
    struct sig_dsp_Oscillator* osc = sig_dsp_LFTriangle_new(&allocator,
        context, NULL);
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1500.0f, NULL);
    generateAndAssertEOC(32, osc, osc->outputs.eoc);
}

void test_sig_dsp_LFTriangle_new_completesOneCyclePerSecond(void) {
    struct sig_dsp_Oscillator* triangle = sig_dsp_LFTriangle_new(&allocator,
        context, NULL);
    generateAndAssertCyclesPerSecond(1, triangle, triangle->outputs.eoc);
}

void test_sig_dsp_WavetableOscillator_eoc(void) {
    struct sig_dsp_WavetableOscillator* osc =
        sig_dsp_WavetableOscillator_new(&allocator, context, NULL);
    osc->wavetable = sig_Buffer_new(&allocator, 64, NULL);
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1500.0f, NULL);
    osc->inputs.phaseOffset = context->unity->outputs.main;
    generateAndAssertEOC(32, osc, osc->outputs.eoc);
}

void test_sig_dsp_WavetableBankOscillator_eoc(void) {
    struct sig_dsp_WavetableBankOscillator* osc =
        sig_dsp_WavetableBankOscillator_new(&allocator, context, NULL);
    osc->wavetables = newConstantWavetableBank(4);
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1500.0f, NULL);
    osc->inputs.phaseOffset = context->unity->outputs.main;
    generateAndAssertEOC(32, osc, osc->outputs.eoc);
}

void test_sig_dsp_AdditiveWavetableBankOscillator_eoc(void) {
    struct sig_dsp_AdditiveWavetableBankOscillator* osc =
        sig_dsp_AdditiveWavetableBankOscillator_new(&allocator, context, NULL);
    osc->wavetables = newStandardWavetableBank(6, 2048, 20.0f, 2000.0f,
        sig_HarmonicTaper_NONE);
    osc->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1500.0f, NULL);
    osc->inputs.phaseOffset = context->unity->outputs.main;
    generateAndAssertEOC(32, osc, osc->outputs.eoc);
}

struct sig_dsp_TwoOpFM* newTwoOpFM(void) {
    struct sig_dsp_TwoOpFM* fm = sig_dsp_TwoOpFM_new(&allocator, context, NULL);
    fm->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 1500.0f, NULL);
    fm->inputs.ratio = sig_AudioBlock_newWithValue(&allocator, audioSettings,
        2.0f, NULL);
    fm->inputs.index = context->unity->outputs.main;

    return fm;
}

void test_sig_dsp_WavetableOscillator_new_playsConcertA(void) {
    struct sig_dsp_WavetableOscillator* osc =
        sig_dsp_WavetableOscillator_new(&allocator, context, NULL);
    osc->wavetable = sig_Buffer_new(&allocator, 64, NULL);
    generateAndAssertCyclesPerSecond(440, osc, osc->outputs.eoc);
}

void test_sig_dsp_WavetableBankOscillator_new_playsConcertA(void) {
    struct sig_dsp_WavetableBankOscillator* osc =
        sig_dsp_WavetableBankOscillator_new(&allocator, context, NULL);
    osc->wavetables = newConstantWavetableBank(4);
    generateAndAssertCyclesPerSecond(440, osc, osc->outputs.eoc);
}

void test_sig_dsp_AdditiveWavetableBankOscillator_new_playsConcertA(void) {
    struct sig_dsp_AdditiveWavetableBankOscillator* osc =
        sig_dsp_AdditiveWavetableBankOscillator_new(&allocator, context, NULL);
    osc->wavetables = newStandardWavetableBank(6, 2048, 20.0f, 2000.0f,
        sig_HarmonicTaper_NONE);
    generateAndAssertCyclesPerSecond(440, osc, osc->outputs.eoc);
}

void test_sig_dsp_TwoOpFM_eoc(void) {
    struct sig_dsp_TwoOpFM* carrier = newTwoOpFM();
    generateAndAssertEOC(32, carrier, carrier->outputs.carrierEOC);

    struct sig_dsp_TwoOpFM* modulator = newTwoOpFM();
    generateAndAssertEOC(16, modulator, modulator->outputs.modulatorEOC);
}

void test_sig_dsp_TwoOpFM_new_playsBothOperatorsAtConcertA(void) {
    struct sig_dsp_TwoOpFM* carrier = sig_dsp_TwoOpFM_new(&allocator, context,
        NULL);
    generateAndAssertCyclesPerSecond(440, carrier,
        carrier->outputs.carrierEOC);

    struct sig_dsp_TwoOpFM* modulator = sig_dsp_TwoOpFM_new(&allocator,
        context, NULL);
    generateAndAssertCyclesPerSecond(440, modulator,
        modulator->outputs.modulatorEOC);
}

void test_sig_dsp_FastLFSineOscillator(void) {
    struct sig_dsp_FastLFSineOscillator* sine =
        sig_dsp_FastLFSineOscillator_new(&allocator, context, NULL);
    sine->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f, NULL);

    // A quarter of a cycle is 25 blocks long.
    generateAndAssertLastSample(1.0f, 25, sine, sine->outputs.main);
    generateAndAssertLastSample(0.0f, 25, sine, sine->outputs.main);
    generateAndAssertLastSample(-1.0f, 25, sine, sine->outputs.main);
    generateAndAssertLastSample(0.0f, 25, sine, sine->outputs.main);
}

void test_sig_dsp_FastLFSineOscillator_new_completesOneCyclePerSecond(void) {
    struct sig_dsp_FastLFSineOscillator* sine =
        sig_dsp_FastLFSineOscillator_new(&allocator, context, NULL);

    // A quarter of a cycle is 250 blocks long.
    generateAndAssertLastSample(1.0f, 250, sine, sine->outputs.main);
    generateAndAssertLastSample(-1.0f, 500, sine, sine->outputs.main);
}

void test_sig_dsp_Phasor_new_completesOneCyclePerSecond(void) {
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);

    // Half of a cycle is 500 blocks long.
    generateAndAssertLastSample(0.5f, 500, phasor, phasor->outputs.main);
}

void test_sig_dsp_TiltEQ_passesSourceAtZeroGain(void) {
    struct sig_dsp_TiltEQ* eq = newTiltEQ(0.0f);
    const float pattern[4] = {1.0f, 0.5f, -1.0f, 0.25f};
    eq->inputs.source = newPatternBlock(pattern);

    eq->signal.generate(eq);

    testAssertBlockRepeatsPattern(pattern, eq->outputs.main);
}

void test_sig_dsp_TiltEQ_positiveGainBoostsHighs(void) {
    // The low frequencies are cut by 30 dB, which halves them five times.
    generateAndAssertTiltEQLevel(0.03125f, 1.0f, lowestFrequency);

    // The high frequencies are boosted by 6 dB, which doubles them.
    generateAndAssertTiltEQLevel(2.0f, 1.0f, highestFrequency);
}

void test_sig_dsp_TiltEQ_negativeGainBoostsLows(void) {
    generateAndAssertTiltEQLevel(2.0f, -1.0f, lowestFrequency);
    generateAndAssertTiltEQLevel(0.03125f, -1.0f, highestFrequency);
}

struct sig_dsp_OnePole* newOnePole(const struct sig_spec_Signal* spec,
    float frequency) {
    struct sig_dsp_OnePole* filter = sig_Signal_new(&allocator, context,
        spec, NULL);
    filter->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, frequency, NULL);

    return filter;
}

void test_sig_dsp_OnePoleLowPass(void) {
    // At this cutoff frequency, the filter's time constant is 10 ms, which is
    // the time it takes to cover 63.2% of a step.
    struct sig_dsp_OnePole* filter = newOnePole(&sig_dsp_OnePoleLowPass_spec,
        15.915494f);
    filter->inputs.source = context->unity->outputs.main;

    generateAndAssertLastSample(0.632121f, 10, filter, filter->outputs.main);
    generateAndAssertLastSample(1.0f, 200, filter, filter->outputs.main);
}

// The sine's cycle must be a whole number of samples that divides evenly into
// a block.
void generateAndAssertSineLevel(float expected, float frequency,
    void* filter, float_array_ptr output) {
    const size_t blockSize = audioSettings->blockSize;
    const size_t numBlocks = 100;

    // The sine is quiet, so that the Ladder doesn't saturate.
    const float level = 0.01f;
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(frequency, sine, "frequency");
    connectValueAndAssertSuccess(level, sine, "mul");
    connectAndAssertSuccess(sine, "main", filter, "source");

    // The filter settles for the first half of the blocks.
    float sum = 0.0f;
    for (size_t block = 0; block < numBlocks * 2; block++) {
        sine->signal.generate(sine);
        ((struct sig_Signal*) filter)->generate(filter);
        for (size_t i = 0; block >= numBlocks && i < blockSize; i++) {
            float sample = FLOAT_ARRAY(output)[i] / level;
            sum += sample * sample;
        }
    }

    // The peak is the root mean square level times the square root of 2.
    TEST_ASSERT_FLOAT_WITHIN(0.01f, expected,
        sqrtf(2.0f * sum / (float) (numBlocks * blockSize)));
}

void generateAndAssertOnePoleFollowsFrequency(struct sig_dsp_OnePole* filter) {
    generateAndAssertSineLevel(0.707f, 1000.0f, filter, filter->outputs.main);

    filter->inputs.frequency = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 2000.0f, NULL);
    generateAndAssertSineLevel(0.707f, 2000.0f, filter, filter->outputs.main);
}

void test_sig_dsp_OnePoleLowPass_isThreeDecibelsDownAtCutoff(void) {
    generateAndAssertOnePoleFollowsFrequency(
        newOnePole(&sig_dsp_OnePoleLowPass_spec, 1000.0f));
}

void test_sig_dsp_OnePoleHighPass_isThreeDecibelsDownAtCutoff(void) {
    generateAndAssertOnePoleFollowsFrequency(
        newOnePole(&sig_dsp_OnePoleHighPass_spec, 1000.0f));
}

void test_sig_dsp_OnePoleHighPass_blocksConstantSource(void) {
    struct sig_dsp_OnePole* filter = newOnePole(&sig_dsp_OnePoleHighPass_spec,
        1000.0f);
    filter->inputs.source = newPatternBlock(lowestFrequency);
    generateAndAssertLastSample(0.0f, 10, filter, filter->outputs.main);
}

void test_sig_dsp_OnePoleHighPass_passesHighestFrequency(void) {
    struct sig_dsp_OnePole* filter = newOnePole(&sig_dsp_OnePoleHighPass_spec,
        5000.0f);
    filter->inputs.source = newPatternBlock(highestFrequency);
    generateAndAssertLastSample(1.0f, 10, filter, filter->outputs.main);
}

void test_sig_dsp_OnePoleLowPass_new_cutsOffAtOneKilohertz(void) {
    struct sig_dsp_OnePole* filter = sig_dsp_OnePoleLowPass_new(&allocator,
        context, NULL);
    generateAndAssertSineLevel(0.707f, 1000.0f, filter, filter->outputs.main);
}

void test_sig_dsp_OnePoleHighPass_new_cutsOffAtOneKilohertz(void) {
    struct sig_dsp_OnePole* filter = sig_dsp_OnePoleHighPass_new(&allocator,
        context, NULL);
    generateAndAssertSineLevel(0.707f, 1000.0f, filter, filter->outputs.main);
}

void test_sig_dsp_SVF_new_cutsOffAtOneKilohertz(void) {
    // Without resonance, the filter is 6 dB down at its cutoff.
    struct sig_dsp_SVF* svf = sig_dsp_SVF_new(&allocator, context, NULL);
    generateAndAssertSineLevel(0.5f, 1000.0f, svf, svf->outputs.low);
}

void test_sig_dsp_SVFLowPass_new_cutsOffAtOneKilohertz(void) {
    // Without resonance, the filter is 6 dB down at its cutoff.
    struct sig_dsp_SVFLowPass* svf = sig_dsp_SVFLowPass_new(&allocator,
        context, NULL);
    generateAndAssertSineLevel(0.5f, 1000.0f, svf, svf->outputs.main);
}

void test_sig_dsp_Ladder_new_cutsOffAtOneKilohertz(void) {
    // Without resonance, each of the four poles is 3 dB down at the cutoff.
    struct sig_dsp_Ladder* ladder = sig_dsp_Ladder_new(&allocator, context,
        NULL);
    generateAndAssertSineLevel(0.25f, 1000.0f, ladder, ladder->outputs.main);
}

void test_sig_dsp_TiltEQ_new_boostsBelowOneKilohertz(void) {
    // A gain of -1.0 doubles frequencies far below the centre frequency.
    struct sig_dsp_TiltEQ* eq = sig_dsp_TiltEQ_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(-1.0f, eq, "gain");
    generateAndAssertSineLevel(2.0f, 40.0f, eq, eq->outputs.main);
}

void test_sig_dsp_Delay_spec(void) {
    struct sig_dsp_Delay* delay = sig_dsp_Delay_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(6.0f, delay, "source");

    delay->signal.generate(delay);
    testAssertBlockContainsValueOnly(6.0f, delay->outputs.main);

    setAndAssertSuccess(delay, "maxDelayTime",
        10.0f / audioSettings->sampleRate);
    sig_Signal_prepare(delay, context, NULL);
    connectValueAndAssertSuccess(10.0f / audioSettings->sampleRate, delay,
        "delayTime");
    delay->signal.generate(delay);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f,
        FLOAT_ARRAY(delay->outputs.main)[9]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 6.0f,
        FLOAT_ARRAY(delay->outputs.main)[10]);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.delay", sig_dsp_Delay_spec.name);
}

void test_sig_dsp_DelayTap_spec(void) {
    struct sig_dsp_Delay* delayTap = sig_dsp_DelayTap_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(6.0f, delayTap, "source");

    delayTap->signal.generate(delayTap);
    testAssertBlockContainsValueOnly(6.0f, delayTap->outputs.main);

    delayTap->delayLine = sig_DelayLine_new(&allocator, 96, NULL);
    connectValueAndAssertSuccess(48.0f / audioSettings->sampleRate, delayTap,
        "delayTime");
    delayTap->signal.generate(delayTap);
    testAssertBlockContainsValueOnly(0.0f, delayTap->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.delayTap", sig_dsp_DelayTap_spec.name);
}

void test_sig_dsp_DelayWrite_spec(void) {
    struct sig_dsp_DelayWrite* delayWrite = sig_dsp_DelayWrite_new(&allocator,
        context, NULL);
    delayWrite->delayLine = sig_DelayLine_new(&allocator, 96, NULL);
    connectValueAndAssertSuccess(6.0f, delayWrite, "source");

    delayWrite->signal.generate(delayWrite);

    // The delay line contains one block.
    TEST_ASSERT_EQUAL_FLOAT(6.0f,
        sig_DelayLine_readAt(delayWrite->delayLine, 48));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_DelayLine_readAt(delayWrite->delayLine, 49));
    TEST_ASSERT_EQUAL_STRING("sig.dsp.delayWrite",
        sig_dsp_DelayWrite_spec.name);
}

void test_sig_dsp_Comb_spec(void) {
    struct sig_dsp_Comb* comb = sig_dsp_Comb_new(&allocator, context, NULL);
    setAndAssertSuccess(comb, "maxDelayTime",
        10.0f / audioSettings->sampleRate);
    sig_Signal_prepare(comb, context, NULL);
    connectValueAndAssertSuccess(1.0f, comb, "source");
    connectValueAndAssertSuccess(10.0f / audioSettings->sampleRate, comb,
        "delayTime");
    connectValueAndAssertSuccess(0.5f, comb, "feedbackGain");
    connectValueAndAssertSuccess(0.5f, comb, "lpfCoefficient");

    comb->signal.generate(comb);

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, FLOAT_ARRAY(comb->outputs.main)[9]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f,
        FLOAT_ARRAY(comb->outputs.main)[10]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.25f,
        FLOAT_ARRAY(comb->outputs.main)[20]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.375f,
        FLOAT_ARRAY(comb->outputs.main)[21]);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.comb", sig_dsp_Comb_spec.name);
}

void test_sig_dsp_Allpass_spec(void) {
    struct sig_dsp_Allpass* allpass = sig_dsp_Allpass_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(1.0f, allpass, "source");

    allpass->signal.generate(allpass);
    testAssertBlockContainsValueOnly(1.0f, allpass->outputs.main);

    setAndAssertSuccess(allpass, "maxDelayTime",
        10.0f / audioSettings->sampleRate);
    sig_Signal_prepare(allpass, context, NULL);
    connectValueAndAssertSuccess(10.0f / audioSettings->sampleRate, allpass,
        "delayTime");
    connectValueAndAssertSuccess(0.5f, allpass, "g");
    allpass->signal.generate(allpass);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.5f,
        FLOAT_ARRAY(allpass->outputs.main)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.25f,
        FLOAT_ARRAY(allpass->outputs.main)[10]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.625f,
        FLOAT_ARRAY(allpass->outputs.main)[20]);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.allpass", sig_dsp_Allpass_spec.name);
}

void generateAndAssertOutput(float expected, size_t numBlocks, void* signal,
    const char* outputName) {
    struct sig_test_Amplifier* reader = newAmplifier();
    connectAndAssertSuccess(signal, outputName, reader, "source");
    generateAndAssertLastSample(expected, numBlocks, signal,
        reader->inputs.source);
}

// Starts an oscillator a quarter of the way through its cycle, with an
// amplitude of 2.0 and an offset of 10.0. Asserts its values a quarter of a
// cycle apart.
void generateAndAssertScaledOscillator(void* oscillator,
    float expectedFirst, float expectedSecond, float expectedThird) {
    connectValueAndAssertSuccess(1000.0f, oscillator, "frequency");
    connectValueAndAssertSuccess(0.25f, oscillator, "phaseOffset");
    connectValueAndAssertSuccess(2.0f, oscillator, "mul");
    connectValueAndAssertSuccess(10.0f, oscillator, "add");
    struct sig_test_Amplifier* reader = newAmplifier();
    connectAndAssertSuccess(oscillator, "main", reader, "source");
    connectAndAssertSuccess(oscillator, "eoc", reader, "gain");

    ((struct sig_Signal*) oscillator)->generate(oscillator);

    // Each cycle is 48 samples long.
    float_array_ptr out = reader->inputs.source;
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, expectedFirst, FLOAT_ARRAY(out)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, expectedSecond, FLOAT_ARRAY(out)[12]);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, expectedThird, FLOAT_ARRAY(out)[24]);
}

void test_sig_dsp_OnePoleLowPass_spec(void) {
    struct sig_dsp_OnePole* filter = sig_dsp_OnePoleLowPass_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(6.0f, filter, "source");
    connectValueAndAssertSuccess(1000.0f, filter, "frequency");
    generateAndAssertOutput(6.0f, 10, filter, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.onePoleLowPass",
        sig_dsp_OnePoleLowPass_spec.name);
}

void test_sig_dsp_OnePoleHighPass_spec(void) {
    struct sig_dsp_OnePole* filter = sig_dsp_OnePoleHighPass_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(1000.0f, filter, "frequency");
    filter->inputs.source = newPatternBlock(highestFrequency);
    generateAndAssertOutput(1.0f, 10, filter, "main");

    connectValueAndAssertSuccess(6.0f, filter, "source");
    generateAndAssertOutput(0.0f, 10, filter, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.onePoleHighPass",
        sig_dsp_OnePoleHighPass_spec.name);
}

void test_sig_dsp_Value_spec(void) {
    struct sig_dsp_Value* value = sig_dsp_Value_new(&allocator, context, NULL);
    generateAndAssertOutput(1.0f, 1, value, "main");

    setAndAssertSuccess(value, "value", 6.0f);
    generateAndAssertOutput(6.0f, 1, value, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.value", sig_dsp_Value_spec.name);
}

void test_sig_dsp_Phasor_spec(void) {
    struct sig_dsp_Phasor* phasor = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(500.0f, phasor, "frequency");

    // Each block contains half of a cycle, which is 48 of its 96 samples.
    generateAndAssertOutput(47.0f / 96.0f, 1, phasor, "main");
    generateAndAssertOutput(95.0f / 96.0f, 1, phasor, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.phasor", sig_dsp_Phasor_spec.name);
}

void test_sig_dsp_RatioPhasor_spec(void) {
    struct sig_dsp_Phasor* reference = sig_dsp_Phasor_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(100.0f, reference, "frequency");
    struct sig_dsp_RatioPhasor* phasor = sig_dsp_RatioPhasor_new(&allocator,
        context, NULL);
    connectAndAssertSuccess(reference, "main", phasor, "reference");
    connectValueAndAssertSuccess(3.0f, phasor, "numerator");
    connectValueAndAssertSuccess(2.0f, phasor, "denominator");
    connectValueAndAssertSuccess(1.0f, phasor, "octaves");
    setAndAssertSuccess(phasor, "glide", 0.0f);
    setAndAssertSuccess(phasor, "maxFrequency", 1000.0f);

    reference->signal.generate(reference);

    // An octave above a ratio of 3:2 is three times as fast.
    generateAndAssertOutput(3.0f * 47.0f / 480.0f, 1, phasor, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.ratioPhasor",
        sig_dsp_RatioPhasor_spec.name);
}

void test_sig_dsp_SineOscillator_spec(void) {
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    generateAndAssertScaledOscillator(sine, 12.0f, 10.0f, 8.0f);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.sineOscillator",
        sig_dsp_SineOscillator_spec.name);
}

void test_sig_dsp_LFTriangle_spec(void) {
    struct sig_dsp_Oscillator* triangle = sig_dsp_LFTriangle_new(&allocator,
        context, NULL);
    generateAndAssertScaledOscillator(triangle, 10.0f, 8.0f, 10.0f);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.lfTriangle",
        sig_dsp_LFTriangle_spec.name);
}

void test_sig_dsp_FastLFSineOscillator_spec(void) {
    struct sig_dsp_FastLFSineOscillator* sine =
        sig_dsp_FastLFSineOscillator_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(10.0f, sine, "frequency");
    connectValueAndAssertSuccess(2.0f, sine, "mul");
    connectValueAndAssertSuccess(10.0f, sine, "add");

    // A quarter of a cycle is 25 blocks long.
    generateAndAssertOutput(12.0f, 25, sine, "main");
    generateAndAssertOutput(10.0f, 25, sine, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.fastLFSineOscillator",
        sig_dsp_FastLFSineOscillator_spec.name);
}

void test_sig_dsp_SVF_spec(void) {
    struct sig_dsp_SVF* filter = sig_dsp_SVF_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(6.0f, filter, "source");
    connectValueAndAssertSuccess(1000.0f, filter, "frequency");
    connectValueAndAssertSuccess(0.5f, filter, "resonance");

    // The source is constant, so it only passes through the low pass response.
    generateAndAssertOutput(6.0f, 200, filter, "low");
    generateAndAssertOutput(0.0f, 1, filter, "band");
    generateAndAssertOutput(0.0f, 1, filter, "high");
    generateAndAssertOutput(6.0f, 1, filter, "notch");
    generateAndAssertOutput(-6.0f, 1, filter, "peak");
    generateAndAssertOutput(6.0f, 1, filter, "all");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.svf", sig_dsp_SVF_spec.name);
}

void test_sig_dsp_SVFLowPass_spec(void) {
    struct sig_dsp_SVFLowPass* filter = sig_dsp_SVFLowPass_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(6.0f, filter, "source");
    connectValueAndAssertSuccess(1000.0f, filter, "frequency");
    connectValueAndAssertSuccess(0.5f, filter, "resonance");

    generateAndAssertOutput(6.0f, 200, filter, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.svfLowPass",
        sig_dsp_SVFLowPass_spec.name);
}

void test_sig_dsp_Ladder_spec(void) {
    struct sig_dsp_Ladder* ladder = sig_dsp_Ladder_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(0.01f, ladder, "source");
    connectValueAndAssertSuccess(1000.0f, ladder, "frequency");
    connectValueAndAssertSuccess(0.0f, ladder, "resonance");
    setAndAssertSuccess(ladder, "passbandGain", 0.25f);

    // Without resonance, a quiet constant source passes through every pole.
    generateAndAssertOutput(0.01f, 200, ladder, "main");
    generateAndAssertOutput(0.01f, 1, ladder, "twoPole");
    generateAndAssertOutput(0.01f, 1, ladder, "fourPole");

    connectValueAndAssertSuccess(1.0f, ladder, "inputGain");
    connectValueAndAssertSuccess(2.0f, ladder, "pole1Gain");
    connectValueAndAssertSuccess(3.0f, ladder, "pole2Gain");
    connectValueAndAssertSuccess(4.0f, ladder, "pole3Gain");
    connectValueAndAssertSuccess(5.0f, ladder, "pole4Gain");
    generateAndAssertOutput(0.15f, 1, ladder, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.ladder", sig_dsp_Ladder_spec.name);
}

void test_sig_dsp_TiltEQ_spec(void) {
    struct sig_dsp_TiltEQ* eq = sig_dsp_TiltEQ_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(3.0f, eq, "source");
    connectValueAndAssertSuccess(1000.0f, eq, "frequency");
    connectValueAndAssertSuccess(-1.0f, eq, "gain");

    generateAndAssertOutput(6.0f, 200, eq, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.tiltEQ", sig_dsp_TiltEQ_spec.name);
}

void test_sig_dsp_ScaleOffset_spec(void) {
    struct sig_dsp_ScaleOffset* scaleOffset = sig_dsp_ScaleOffset_new(
        &allocator, context, NULL);
    connectValueAndAssertSuccess(3.0f, scaleOffset, "source");
    setAndAssertSuccess(scaleOffset, "scale", 2.0f);
    setAndAssertSuccess(scaleOffset, "offset", 0.5f);

    scaleOffset->signal.generate(scaleOffset);

    testAssertBlockContainsValueOnly(6.5f, scaleOffset->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.scaleOffset",
        sig_dsp_ScaleOffset_spec.name);
}

void test_sig_dsp_Add_spec(void) {
    struct sig_dsp_BinaryOp* add = sig_dsp_Add_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(6.0f, add, "left");
    connectValueAndAssertSuccess(3.0f, add, "right");

    add->signal.generate(add);

    testAssertBlockContainsValueOnly(9.0f, add->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.add", sig_dsp_Add_spec.name);
}

void test_sig_dsp_Sub_spec(void) {
    struct sig_dsp_BinaryOp* sub = sig_dsp_Sub_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(6.0f, sub, "left");
    connectValueAndAssertSuccess(3.0f, sub, "right");

    sub->signal.generate(sub);

    testAssertBlockContainsValueOnly(3.0f, sub->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.sub", sig_dsp_Sub_spec.name);
}

void test_sig_dsp_Mul_spec(void) {
    struct sig_dsp_BinaryOp* mul = sig_dsp_Mul_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(6.0f, mul, "left");
    connectValueAndAssertSuccess(3.0f, mul, "right");

    mul->signal.generate(mul);

    testAssertBlockContainsValueOnly(18.0f, mul->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.mul", sig_dsp_Mul_spec.name);
}

void test_sig_dsp_Div_spec(void) {
    struct sig_dsp_BinaryOp* div = sig_dsp_Div_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(6.0f, div, "left");
    connectValueAndAssertSuccess(3.0f, div, "right");

    div->signal.generate(div);

    testAssertBlockContainsValueOnly(2.0f, div->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.div", sig_dsp_Div_spec.name);
}

void test_sig_dsp_Invert_spec(void) {
    struct sig_dsp_Invert* invert = sig_dsp_Invert_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(6.0f, invert, "source");

    invert->signal.generate(invert);

    testAssertBlockContainsValueOnly(-6.0f, invert->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.invert", sig_dsp_Invert_spec.name);
}

void test_sig_dsp_Detent_spec(void) {
    struct sig_dsp_Detent* detent = sig_dsp_Detent_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(0.75f, detent, "source");
    setAndAssertSuccess(detent, "tolerance", 0.25f);

    detent->signal.generate(detent);

    testAssertBlockContainsValueOnly(1.0f, detent->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.detent", sig_dsp_Detent_spec.name);
}

void test_sig_dsp_LinearMap_spec(void) {
    struct sig_dsp_LinearMap* map = sig_dsp_LinearMap_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(4.0f, map, "source");
    setAndAssertSuccess(map, "fromMin", 2.0f);
    setAndAssertSuccess(map, "fromMax", 10.0f);
    setAndAssertSuccess(map, "toMin", 100.0f);
    setAndAssertSuccess(map, "toMax", 200.0f);

    map->signal.generate(map);

    testAssertBlockContainsValueOnly(125.0f, map->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.linearMap", sig_dsp_LinearMap_spec.name);
}

void test_sig_dsp_LinearToFreq_spec(void) {
    struct sig_dsp_LinearToFreq* freq = sig_dsp_LinearToFreq_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(1.0f, freq, "source");
    setAndAssertSuccess(freq, "middleFreq", 440.0f);

    freq->signal.generate(freq);

    testAssertBlockContainsValueOnly(880.0f, freq->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.linearToFreq",
        sig_dsp_LinearToFreq_spec.name);
}

void test_sig_dsp_Tanh_spec(void) {
    struct sig_dsp_Tanh* saturator = sig_dsp_Tanh_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(0.5f, saturator, "source");

    saturator->signal.generate(saturator);

    testAssertBlockContainsValueOnly(0.46211716f, saturator->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.tanh", sig_dsp_Tanh_spec.name);
}

void test_sig_dsp_Branch_spec(void) {
    struct sig_dsp_Branch* branch = sig_dsp_Branch_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(2.0f, branch, "off");
    connectValueAndAssertSuccess(3.0f, branch, "on");

    connectValueAndAssertSuccess(0.0f, branch, "condition");
    branch->signal.generate(branch);
    testAssertBlockContainsValueOnly(2.0f, branch->outputs.main);

    connectValueAndAssertSuccess(1.0f, branch, "condition");
    branch->signal.generate(branch);
    testAssertBlockContainsValueOnly(3.0f, branch->outputs.main);

    TEST_ASSERT_EQUAL_STRING("sig.dsp.branch", sig_dsp_Branch_spec.name);
}

void test_sig_dsp_Sine_spec(void) {
    struct sig_dsp_Sine* sine = sig_dsp_Sine_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(sig_PI / 2.0f, sine, "source");

    sine->signal.generate(sine);

    testAssertBlockContainsValueOnly(1.0f, sine->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.sine", sig_dsp_Sine_spec.name);
}

void test_sig_dsp_LinearXFade_spec(void) {
    struct sig_dsp_LinearXFade* fade = sig_dsp_LinearXFade_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(2.0f, fade, "left");
    connectValueAndAssertSuccess(4.0f, fade, "right");
    connectValueAndAssertSuccess(0.5f, fade, "mix");

    fade->signal.generate(fade);

    testAssertBlockContainsValueOnly(3.5f, fade->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.linearXFade",
        sig_dsp_LinearXFade_spec.name);
}

void test_sig_dsp_SineWavefolder_spec(void) {
    struct sig_dsp_SineWavefolder* folder = sig_dsp_SineWavefolder_new(
        &allocator, context, NULL);
    connectValueAndAssertSuccess(0.5f, folder, "source");
    connectValueAndAssertSuccess(2.0f, folder, "gain");
    connectValueAndAssertSuccess(sig_PI, folder, "factor");

    folder->signal.generate(folder);

    testAssertBlockContainsValueOnly(2.5f, folder->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.sineWavefolder",
        sig_dsp_SineWavefolder_spec.name);
}

void test_sig_dsp_EMA_spec(void) {
    struct sig_dsp_EMA* ema = sig_dsp_EMA_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(4.0f, ema, "source");
    setAndAssertSuccess(ema, "alpha", 0.5f);

    ema->signal.generate(ema);

    const float expected[4] = {2.0f, 3.0f, 3.5f, 3.75f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(ema->outputs.main), 4);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.ema", sig_dsp_EMA_spec.name);
}

void test_sig_dsp_Smooth_spec(void) {
    struct sig_dsp_Smooth* smooth = sig_dsp_Smooth_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(1.0f, smooth, "source");
    setAndAssertSuccess(smooth, "time", 1.0f / audioSettings->sampleRate);

    smooth->signal.generate(smooth);

    // Each sample is 60 dB closer to the source.
    const float expected[2] = {0.999f, 0.999999f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(smooth->outputs.main),
        2);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.smooth", sig_dsp_Smooth_spec.name);
}

void test_sig_dsp_ToggleGate_spec(void) {
    struct sig_dsp_ToggleGate* gate = sig_dsp_ToggleGate_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(1.0f, gate, "trigger");

    gate->signal.generate(gate);

    testAssertBlockContainsValueOnly(1.0f, gate->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.toggleGate",
        sig_dsp_ToggleGate_spec.name);
}

void test_sig_dsp_GatedTimer_spec(void) {
    const float expected[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    struct sig_dsp_GatedTimer* timer = sig_dsp_GatedTimer_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(1.0f, timer, "gate");
    connectValueAndAssertSuccess(4.0f / audioSettings->sampleRate, timer,
        "duration");
    connectValueAndAssertSuccess(1.0f, timer, "loop");

    timer->signal.generate(timer);

    testAssertBlockRepeatsPattern(expected, timer->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.gatedTimer",
        sig_dsp_GatedTimer_spec.name);
}

void test_sig_dsp_TimedTriggerCounter_spec(void) {
    struct sig_dsp_TimedTriggerCounter* counter =
        sig_dsp_TimedTriggerCounter_new(&allocator, context, NULL);
    struct sig_test_Amplifier* source = newAmplifier();
    connectAndAssertSuccess(source, "main", counter, "source");
    connectValueAndAssertSuccess(4.0f / audioSettings->sampleRate, counter,
        "duration");
    connectValueAndAssertSuccess(1.0f, counter, "count");

    sig_fillWithSilence(source->outputs.main, audioSettings->blockSize);
    FLOAT_ARRAY(source->outputs.main)[1] = 1.0f;
    counter->signal.generate(counter);

    const float expected[6] = {0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(counter->outputs.main), 6);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.timedTriggerCounter",
        sig_dsp_TimedTriggerCounter_spec.name);
}

void test_sig_dsp_Accumulate_spec(void) {
    struct sig_dsp_Accumulate* accumulate = sig_dsp_Accumulate_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(1.0f, accumulate, "source");
    connectValueAndAssertSuccess(1.0f, accumulate, "reset");
    setAndAssertSuccess(accumulate, "accumulatorStart", 0.25f);
    setAndAssertSuccess(accumulate, "wrap", 1.0f);
    setAndAssertSuccess(accumulate, "maxValue", 2.0f);

    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(0.25f, accumulate->outputs.main);
    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(1.25f, accumulate->outputs.main);
    accumulate->signal.generate(accumulate);
    testAssertBlockContainsValueOnly(0.25f, accumulate->outputs.main);

    TEST_ASSERT_EQUAL_STRING("sig.dsp.accumulate",
        sig_dsp_Accumulate_spec.name);
}

void test_sig_dsp_DCBlock_spec(void) {
    struct sig_dsp_DCBlock* dcBlock = sig_dsp_DCBlock_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(1.0f, dcBlock, "source");
    setAndAssertSuccess(dcBlock, "frequency", 3819.7186f);

    dcBlock->signal.generate(dcBlock);

    // At this frequency, each sample is half of the previous one.
    const float expected[3] = {1.0f, 0.5f, 0.25f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(dcBlock->outputs.main), 3);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.dcBlock", sig_dsp_DCBlock_spec.name);
}

void test_sig_dsp_NoiseGate_spec(void) {
    struct sig_dsp_NoiseGate* noiseGate = sig_dsp_NoiseGate_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(0.5f, noiseGate, "source");
    connectValueAndAssertSuccess(0.25f, noiseGate, "threshold");
    setAndAssertSuccess(noiseGate, "scale", 3.0f);
    setAndAssertSuccess(noiseGate, "offset", 1.0f);

    noiseGate->signal.generate(noiseGate);
    testAssertBlockContainsValueOnly(2.5f, noiseGate->outputs.main);

    connectValueAndAssertSuccess(0.75f, noiseGate, "threshold");
    noiseGate->signal.generate(noiseGate);
    testAssertBlockContainsValueOnly(0.0f, noiseGate->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.noiseGate",
        sig_dsp_NoiseGate_spec.name);
}

void test_sig_dsp_SoftClip_spec(void) {
    struct sig_dsp_SoftClip* softClip = sig_dsp_SoftClip_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(0.9f, softClip, "source");
    setAndAssertSuccess(softClip, "threshold", 0.95f);

    softClip->signal.generate(softClip);

    testAssertBlockContainsValueOnly(0.9f, softClip->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.softClip", sig_dsp_SoftClip_spec.name);
}

void test_sig_dsp_ClockDetector_spec(void) {
    struct sig_dsp_ClockDetector* detector = sig_dsp_ClockDetector_new(
        &allocator, context, NULL);
    struct sig_test_Amplifier* source = newAmplifier();
    source->outputs.main = newPulseBlock(24, 0.03f);
    struct sig_test_Amplifier* reader = newAmplifier();
    connectAndAssertSuccess(source, "main", detector, "source");
    setAndAssertSuccess(detector, "threshold", 0.02f);
    connectAndAssertSuccess(detector, "bpm", reader, "source");
    connectAndAssertSuccess(detector, "main", reader, "gain");

    generateAndAssertLastSample(2000.0f, 1, detector, reader->inputs.gain);

    TEST_ASSERT_EQUAL_FLOAT(120000.0f,
        FLOAT_ARRAY(reader->inputs.source)[audioSettings->blockSize - 1]);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.clockDetector",
        sig_dsp_ClockDetector_spec.name);
}

void test_sig_dsp_ClockSource_spec(void) {
    struct sig_dsp_ClockSource* clock = sig_dsp_ClockSource_new(&allocator,
        context, NULL);
    struct sig_test_Amplifier* tap = newAmplifier();
    tap->outputs.main = newPulseBlock(8, 0.03f);
    connectAndAssertSuccess(tap, "main", clock, "tap");
    setAndAssertSuccess(clock, "threshold", 0.02f);

    clock->signal.generate(clock);
    generateAndAssertPulses(6, 12, clock, clock->outputs.main);

    connectValueAndAssertSuccess(0.03f, clock, "pulse");
    clock->signal.generate(clock);
    testAssertBlockContainsValueOnly(1.0f, clock->outputs.main);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.clockSource",
        sig_dsp_ClockSource_spec.name);
}

void test_sig_dsp_ClockPhasor_spec(void) {
    struct sig_dsp_ClockPhasor* phasor = sig_dsp_ClockPhasor_new(&allocator,
        context, NULL);
    struct sig_test_Amplifier* pulse = newAmplifier();
    pulse->outputs.main = newPulseBlock(8, 0.03f);
    connectAndAssertSuccess(pulse, "main", phasor, "pulse");
    setAndAssertSuccess(phasor, "threshold", 0.02f);

    generateAndAssertLastSample(0.875f, 1, phasor, phasor->outputs.main);

    TEST_ASSERT_EQUAL_STRING("sig.dsp.clockPhasor",
        sig_dsp_ClockPhasor_spec.name);
}

void test_sig_dsp_Calibrator_spec(void) {
    struct sig_dsp_Calibrator* calibrator = sig_dsp_Calibrator_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(0.1f, calibrator, "source");
    connectValueAndAssertSuccess(1.0f, calibrator, "gate");
    calibrator->signal.generate(calibrator);
    connectValueAndAssertSuccess(0.0f, calibrator, "gate");

    // The recorded value of 0.1 is now 0 volts.
    generateAndAssertLastSample(0.0f, 1, calibrator,
        calibrator->outputs.main);

    TEST_ASSERT_EQUAL_STRING("sig.dsp.calibrator",
        sig_dsp_Calibrator_spec.name);
}

void test_sig_dsp_Dust_spec(void) {
    struct sig_dsp_Dust* dust = sig_dsp_Dust_new(&allocator, context, NULL);
    setAndAssertSuccess(dust, "bipolar", 1.0f);
    connectValueAndAssertSuccess(audioSettings->sampleRate * 0.5f, dust,
        "density");

    sig_randf_seed(1);
    generateAndAssertDustRange(dust, -1.0f, 1.0f);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.dust", sig_dsp_Dust_spec.name);
}

void test_sig_dsp_TimedGate_spec(void) {
    const float sampleDuration = 1.0f / audioSettings->sampleRate;
    struct sig_dsp_TimedGate* gate = sig_dsp_TimedGate_new(&allocator,
        context, NULL);
    struct sig_test_Amplifier* trigger = newAmplifier();
    connectAndAssertSuccess(trigger, "main", gate, "trigger");
    connectValueAndAssertSuccess(8.0f * sampleDuration, gate, "duration");
    setAndAssertSuccess(gate, "bipolar", 1.0f);
    setAndAssertSuccess(gate, "resetOnTrigger", 1.0f);

    // The second trigger arrives while the gate is open.
    FLOAT_ARRAY(trigger->outputs.main)[0] = -0.5f;
    FLOAT_ARRAY(trigger->outputs.main)[4] = -0.75f;
    gate->signal.generate(gate);

    float expected[16] = {
        -0.5f, -0.5f, -0.5f, -0.5f,
        0.0f, -0.75f, -0.75f, -0.75f, -0.75f, -0.75f, -0.75f, -0.75f, -0.75f,
        0.0f, 0.0f, 0.0f
    };
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, FLOAT_ARRAY(gate->outputs.main),
        16);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.timedGate", sig_dsp_TimedGate_spec.name);
}

struct sig_Buffer* newBufferFromSamples(const float* samples, size_t length) {
    struct sig_Buffer* buffer = sig_Buffer_new(&allocator, length, NULL);
    for (size_t i = 0; i < length; i++) {
        FLOAT_ARRAY(buffer->samples)[i] = samples[i];
    }

    return buffer;
}

struct sig_dsp_Sequencer* newTwoStageSequencer(float firstDuration,
    float secondDuration) {
    const float sampleRate = audioSettings->sampleRate;
    const float durations[2] = {
        firstDuration / sampleRate, secondDuration / sampleRate
    };
    const float values[2] = {1.0f, 2.0f};
    struct sig_dsp_Sequencer* sequencer = sig_dsp_Sequencer_new(&allocator,
        context, NULL);
    sequencer->durations = newBufferFromSamples(durations, 2);
    sequencer->values = newBufferFromSamples(values, 2);

    return sequencer;
}

void test_sig_dsp_Sequencer_scalesHeldValueOnce(void) {
    struct sig_dsp_Sequencer* sequencer = newTwoStageSequencer(4.0f, 4.0f);
    sequencer->inputs.mul = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 3.0f, NULL);
    sequencer->inputs.add = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f, NULL);
    sequencer->parameters.loop = 0.0f;
    sequencer->parameters.holdLastValue = 1.0f;

    // The sequence ends within the first block.
    generateAndAssertLastSample(16.0f, 1, sequencer, sequencer->outputs.main);
    generateAndAssertLastSample(16.0f, 1, sequencer, sequencer->outputs.main);
}


void test_sig_dsp_Sequencer_playsShortStagesForOneSample(void) {
    struct sig_dsp_Sequencer* sequencer = newTwoStageSequencer(0.0f, 0.5f);

    sequencer->signal.generate(sequencer);

    const float expected[4] = {1.0f, 2.0f, 1.0f, 2.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(sequencer->outputs.main), 4);
}


void test_sig_dsp_List_wrapsToOnlyItem(void) {
    const float item = 5.0f;
    const float index[4] = {0.0f, 1.0f, 2.5f, -1.5f};
    struct sig_dsp_List* list = sig_dsp_List_new(&allocator, context, NULL);
    list->list = newBufferFromSamples(&item, 1);
    list->parameters.normalizeIndex = 0.0f;
    list->inputs.index = newPatternBlock(index);

    list->signal.generate(list);
    testAssertBlockContainsValueOnly(5.0f, list->outputs.main);

    list->parameters.interpolate = 1.0f;
    list->signal.generate(list);
    testAssertBlockContainsValueOnly(5.0f, list->outputs.main);
}


struct sig_dsp_Chorus* newChorus(float delayTime) {
    struct sig_dsp_Chorus* chorus = sig_dsp_Chorus_new(&allocator, context,
        NULL);
    sig_Signal_prepare(chorus, context, NULL);
    chorus->inputs.source = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    chorus->inputs.delayTime = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, delayTime / audioSettings->sampleRate, NULL);
    chorus->inputs.speed = context->silence->outputs.main;
    chorus->inputs.width = context->silence->outputs.main;
    chorus->inputs.feedbackGain = context->silence->outputs.main;
    chorus->inputs.feedforwardGain = context->silence->outputs.main;
    chorus->inputs.blend = context->silence->outputs.main;

    return chorus;
}

void test_sig_dsp_Chorus_addsDelayToSource(void) {
    struct sig_dsp_Chorus* chorus = newChorus(10.0f);
    chorus->inputs.blend = context->unity->outputs.main;
    chorus->inputs.feedforwardGain = context->unity->outputs.main;
    FLOAT_ARRAY(chorus->inputs.source)[0] = 0.3f;

    chorus->signal.generate(chorus);

    // The output is the hyperbolic tangent of a third of the sum.
    const float_array_ptr out = chorus->outputs.main;
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0997f, FLOAT_ARRAY(out)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, FLOAT_ARRAY(out)[9]);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0997f, FLOAT_ARRAY(out)[10]);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, FLOAT_ARRAY(out)[11]);
}

void test_sig_dsp_Chorus_subtractsFeedback(void) {
    struct sig_dsp_Chorus* chorus = newChorus(10.0f);
    chorus->inputs.feedforwardGain = context->unity->outputs.main;
    chorus->inputs.feedbackGain = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 0.5f, NULL);
    FLOAT_ARRAY(chorus->inputs.source)[0] = 0.3f;

    chorus->signal.generate(chorus);

    const float_array_ptr out = chorus->outputs.main;
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, FLOAT_ARRAY(out)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0997f, FLOAT_ARRAY(out)[10]);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, -0.0500f, FLOAT_ARRAY(out)[20]);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0250f, FLOAT_ARRAY(out)[30]);
}

void test_sig_dsp_Chorus_modulatesDelayTime(void) {
    struct sig_dsp_Chorus* chorus = newChorus(10.0f);
    chorus->inputs.feedforwardGain = context->unity->outputs.main;
    chorus->inputs.speed = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f, NULL);
    chorus->inputs.width = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f / audioSettings->sampleRate, NULL);

    // The modulator reaches its peak at the end of the 25th block, which adds
    // 10 samples to the delay time.
    generateAndAssertLastSample(0.0f, 24, chorus, chorus->outputs.main);
    FLOAT_ARRAY(chorus->inputs.source)[20] = 0.3f;
    generateAndAssertLastSample(1.0f, 1, chorus, chorus->outputs.modulator);

    const float_array_ptr out = chorus->outputs.main;
    TEST_ASSERT_FLOAT_WITHIN(0.002f, 0.0f, FLOAT_ARRAY(out)[30]);
    TEST_ASSERT_FLOAT_WITHIN(0.002f, 0.0f, FLOAT_ARRAY(out)[39]);
    TEST_ASSERT_FLOAT_WITHIN(0.002f, 0.0997f, FLOAT_ARRAY(out)[40]);
}


void test_sig_dsp_WavetableOscillator_spec(void) {
    struct sig_dsp_WavetableOscillator* osc = sig_dsp_WavetableOscillator_new(
        &allocator, context, NULL);
    osc->wavetable = newSineTable(4096);
    generateAndAssertScaledOscillator(osc, 12.0f, 10.0f, 8.0f);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.wavetableOscillator",
        sig_dsp_WavetableOscillator_spec.name);
}


struct sig_WavetableBank* newSineWavetableBank(void) {
    struct sig_WavetableBank* bank = sig_WavetableBank_new(&allocator, 2,
        4096, NULL);
    sig_Buffer_fillWithSilence(bank->waves[0]);
    sig_Buffer_fillWithWaveform(bank->waves[1], sig_waveform_sine, 4096.0f,
        0.0f, 1.0f);

    return bank;
}

void test_sig_dsp_WavetableBankOscillator_spec(void) {
    struct sig_dsp_WavetableBankOscillator* osc =
        sig_dsp_WavetableBankOscillator_new(&allocator, context, NULL);
    osc->wavetables = newSineWavetableBank();
    connectValueAndAssertSuccess(0.5f, osc, "tableIndex");
    generateAndAssertScaledOscillator(osc, 12.0f, 10.0f, 8.0f);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.wavetableBankOscillator",
        sig_dsp_WavetableBankOscillator_spec.name);
}


struct sig_AdditiveWavetableBank* newSineAdditiveWavetableBank(void) {
    const struct sig_WaveformShape shapes[2] = {
        sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SAW],
        sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SINE]
    };

    return sig_AdditiveWavetableBank_new(&allocator, shapes, 2, 6, 2048,
        20.0f, 20000.0f, sig_HarmonicTaper_NONE, NULL);
}

void test_sig_dsp_AdditiveWavetableBankOscillator_spec(void) {
    struct sig_dsp_AdditiveWavetableBankOscillator* osc =
        sig_dsp_AdditiveWavetableBankOscillator_new(&allocator, context, NULL);
    osc->wavetables = newSineAdditiveWavetableBank();
    connectValueAndAssertSuccess(0.5f, osc, "tableIndex");
    generateAndAssertScaledOscillator(osc, 12.0f, 10.0f, 8.0f);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.additiveWavetableBankOscillator",
        sig_dsp_AdditiveWavetableBankOscillator_spec.name);
}


// Reads three quarters of the way through a sine to where it is at its
// lowest value.
void generateAndAssertScaledReader(void* reader) {
    connectValueAndAssertSuccess(0.25f, reader, "phase");
    connectValueAndAssertSuccess(0.5f, reader, "phaseOffset");
    connectValueAndAssertSuccess(2.0f, reader, "mul");
    connectValueAndAssertSuccess(10.0f, reader, "add");
    generateAndAssertOutput(8.0f, 1, reader, "main");
}

void test_sig_dsp_WavetableReader_spec(void) {
    struct sig_dsp_WavetableReader* reader = sig_dsp_WavetableReader_new(
        &allocator, context, NULL);
    reader->wavetable = newSineTable(4096);
    generateAndAssertScaledReader(reader);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.wavetableReader",
        sig_dsp_WavetableReader_spec.name);
}


void test_sig_dsp_WavetableBankReader_spec(void) {
    struct sig_dsp_WavetableBankReader* reader =
        sig_dsp_WavetableBankReader_new(&allocator, context, NULL);
    reader->wavetables = newSineWavetableBank();
    connectValueAndAssertSuccess(0.5f, reader, "tableIndex");
    generateAndAssertScaledReader(reader);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.wavetableBankReader",
        sig_dsp_WavetableBankReader_spec.name);
}


void test_sig_dsp_AdditiveWavetableBankReader_spec(void) {
    struct sig_dsp_AdditiveWavetableBankReader* reader =
        sig_dsp_AdditiveWavetableBankReader_new(&allocator, context, NULL);
    reader->wavetables = newSineAdditiveWavetableBank();
    connectValueAndAssertSuccess(0.5f, reader, "tableIndex");
    setAndAssertSuccess(reader, "peakRelease", 2.0f);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, reader->parameters.peakRelease);
    generateAndAssertScaledReader(reader);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.additiveWavetableBankReader",
        sig_dsp_AdditiveWavetableBankReader_spec.name);
}


void test_sig_dsp_List_spec(void) {
    const float items[5] = {10.0f, 20.0f, 30.0f, 40.0f, 50.0f};
    struct sig_dsp_List* list = sig_dsp_List_new(&allocator, context, NULL);
    list->list = newBufferFromSamples(items, 5);
    connectValueAndAssertSuccess(2.5f, list, "index");
    setAndAssertSuccess(list, "normalizeIndex", 0.0f);
    setAndAssertSuccess(list, "interpolate", 1.0f);
    setAndAssertSuccess(list, "wrap", 0.0f);

    generateAndAssertOutput(35.0f, 1, list, "main");
    generateAndAssertOutput(2.5f, 1, list, "index");
    generateAndAssertOutput(5.0f, 1, list, "length");

    // The index is past the end of the list, and it does not wrap around.
    connectValueAndAssertSuccess(7.0f, list, "index");
    generateAndAssertOutput(50.0f, 1, list, "main");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.list", sig_dsp_List_spec.name);
}


void test_sig_dsp_Sequencer_spec(void) {
    struct sig_dsp_Sequencer* sequencer = newTwoStageSequencer(2.0f, 2.0f);
    connectValueAndAssertSuccess(2.0f, sequencer, "mul");
    connectValueAndAssertSuccess(10.0f, sequencer, "add");
    setAndAssertSuccess(sequencer, "loop", 0.0f);
    setAndAssertSuccess(sequencer, "resetOnNext", 1.0f);
    setAndAssertSuccess(sequencer, "holdLastValue", 1.0f);
    struct sig_test_Amplifier* reader = newAmplifier();
    connectAndAssertSuccess(sequencer, "main", reader, "source");
    connectAndAssertSuccess(sequencer, "index", reader, "gain");

    sequencer->signal.generate(sequencer);

    // Each stage starts with a zero, which is offset by 10.
    const float expected[6] = {10.0f, 12.0f, 10.0f, 14.0f, 14.0f, 14.0f};
    const float expectedIndex[6] = {0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected,
        FLOAT_ARRAY(reader->inputs.source), 6);
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expectedIndex,
        FLOAT_ARRAY(reader->inputs.gain), 6);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.sequencer",
        sig_dsp_Sequencer_spec.name);
}


// Plays a 100 Hz sine through a Chorus while its modulator sweeps the delay
// through zero, checking that the output does not click.
void generateAndAssertSmoothChorus(float feedbackGain) {
    struct sig_dsp_Oscillator* sine = sig_dsp_SineOscillator_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(100.0f, sine, "frequency");
    connectValueAndAssertSuccess(0.3f, sine, "mul");
    struct sig_dsp_Chorus* chorus = newChorus(3.0f);
    chorus->inputs.source = sine->outputs.main;
    chorus->inputs.feedforwardGain = context->unity->outputs.main;
    connectValueAndAssertSuccess(10.0f, chorus, "speed");
    connectValueAndAssertSuccess(10.0f / audioSettings->sampleRate, chorus,
        "width");
    connectValueAndAssertSuccess(feedbackGain, chorus, "feedbackGain");

    float previous = 0.0f;
    for (size_t block = 0; block < 200; block++) {
        sine->signal.generate(sine);
        chorus->signal.generate(chorus);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            float sample = FLOAT_ARRAY(chorus->outputs.main)[i];
            // A third of the sine changes by up to 0.0013 per sample.
            TEST_ASSERT_FLOAT_WITHIN(0.0015f, previous, sample);
            previous = sample;
        }
    }
}

void test_sig_dsp_Chorus_sweepsThroughZeroWithoutClicks(void) {
    generateAndAssertSmoothChorus(0.0f);
}

void test_sig_dsp_Chorus_sweepsThroughZeroWithFeedbackWithoutClicks(void) {
    generateAndAssertSmoothChorus(0.5f);
}

void test_sig_dsp_Chorus_new_mixesSourceWithDelay(void) {
    struct sig_dsp_Chorus* chorus = sig_dsp_Chorus_new(&allocator, context,
        NULL);
    sig_Signal_prepare(chorus, context, NULL);
    chorus->inputs.source = sig_AudioBlock_newSilent(&allocator,
        audioSettings, NULL);
    FLOAT_ARRAY(chorus->inputs.source)[0] = 0.3f;
    chorus->inputs.delayTime = sig_AudioBlock_newWithValue(&allocator,
        audioSettings, 10.0f / audioSettings->sampleRate, NULL);

    chorus->signal.generate(chorus);

    const float_array_ptr out = chorus->outputs.main;
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0997f, FLOAT_ARRAY(out)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0997f, FLOAT_ARRAY(out)[10]);

    // There is no feedback.
    TEST_ASSERT_FLOAT_WITHIN(0.0002f, 0.0f, FLOAT_ARRAY(out)[20]);
}

void test_sig_dsp_Chorus_new_modulatesOncePerSecond(void) {
    struct sig_dsp_Chorus* chorus = sig_dsp_Chorus_new(&allocator, context,
        NULL);

    // A quarter of a second is 250 blocks long.
    generateAndAssertLastSample(1.0f, 250, chorus, chorus->outputs.modulator);
    generateAndAssertLastSample(0.0f, 250, chorus, chorus->outputs.modulator);
    generateAndAssertLastSample(-1.0f, 250, chorus,
        chorus->outputs.modulator);
}


void test_sig_dsp_Chorus_spec(void) {
    const float sampleRate = audioSettings->sampleRate;
    struct sig_dsp_Chorus* chorus = sig_dsp_Chorus_new(&allocator, context,
        NULL);
    sig_Signal_prepare(chorus, context, NULL);
    connectValueAndAssertSuccess(0.3f, chorus, "source");
    connectValueAndAssertSuccess(10.0f / sampleRate, chorus, "delayTime");
    connectValueAndAssertSuccess(10.0f, chorus, "speed");
    connectValueAndAssertSuccess(5.0f / sampleRate, chorus, "width");
    connectValueAndAssertSuccess(0.5f, chorus, "feedbackGain");
    connectValueAndAssertSuccess(1.0f, chorus, "feedforwardGain");
    connectValueAndAssertSuccess(0.5f, chorus, "blend");

    // The feedback lowers a constant source to two thirds of its level.
    generateAndAssertOutput(0.0997f, 24, chorus, "main");
    generateAndAssertOutput(1.0f, 1, chorus, "modulator");
    TEST_ASSERT_EQUAL_STRING("sig.dsp.chorus", sig_dsp_Chorus_spec.name);
}

void test_sig_dsp_ConstantValue_spec(void) {
    struct sig_dsp_ConstantValue* constant = sig_Signal_new(&allocator,
        context, &sig_dsp_ConstantValue_spec, NULL);
    setAndAssertSuccess(constant, "value", 0.5f);
    generateAndAssertOutput(0.5f, 1, constant, "main");
}

void test_sig_dsp_DustGate_spec(void) {
    struct sig_dsp_DustGate* dustGate = sig_Signal_new(&allocator, context,
        &sig_dsp_DustGate_spec, NULL);
    connectValueAndAssertSuccess(100.0f, dustGate, "density");
    connectValueAndAssertSuccess(0.1f, dustGate, "durationPercentage");
    setAndAssertSuccess(dustGate, "bipolar", 1.0f);
    sig_randf_seed(2);
    generateAndAssertFirstGateLength(48, dustGate);
}

void test_sig_dsp_TwoOpFM_spec(void) {
    struct sig_dsp_TwoOpFM* fm = sig_Signal_new(&allocator, context,
        &sig_dsp_TwoOpFM_spec, NULL);
    connectValueAndAssertSuccess(10.0f, fm, "frequency");
    connectValueAndAssertSuccess(0.0f, fm, "index");
    generateAndAssertOutput(0.0f, 25, fm, "main");

    fm->sineTable = sig_Buffer_new(&allocator, 1024, NULL);
    sig_Buffer_fillWithWaveform(fm->sineTable, sig_waveform_sine, 1024, 0.0f,
        1.0f);

    // A quarter of a cycle is 25 blocks long.
    generateAndAssertOutput(1.0f, 25, fm, "main");
    generateAndAssertOutput(-1.0f, 50, fm, "modulator");
}

void test_sig_dsp_TwoOpFM_destroy_freesSineTable(void) {
    countingAllocator_reset(0);
    sig_dsp_TwoOpFM_destroy(&countingAllocator,
        sig_dsp_TwoOpFM_new(&countingAllocator, context, NULL));
    TEST_ASSERT_EQUAL_size_t(countingAllocator_numAllocations,
        countingAllocator_numFrees);
}

void test_sig_dsp_vocabulary_isSilentWithoutResources(void) {
    const struct sig_spec_Signal* specs[] = {
        &sig_dsp_WavetableOscillator_spec,
        &sig_dsp_WavetableBankOscillator_spec,
        &sig_dsp_AdditiveWavetableBankOscillator_spec,
        &sig_dsp_TwoOpFM_spec,
        &sig_dsp_WavetableReader_spec,
        &sig_dsp_WavetableBankReader_spec,
        &sig_dsp_AdditiveWavetableBankReader_spec,
        &sig_dsp_List_spec,
        &sig_dsp_Sequencer_spec,
        &sig_dsp_Upsample_spec,
        &sig_dsp_Downsample_spec
    };

    for (size_t i = 0; i < sizeof(specs) / sizeof(specs[0]); i++) {
        struct sig_Signal* signal = (struct sig_Signal*) sig_Signal_new(
            &allocator, context, specs[i], NULL);
        for (size_t j = 0; j < specs[i]->numInputs; j++) {
            if (strcmp(specs[i]->inputs[j].name, "source") == 0) {
                connectValueAndAssertSuccess(1.0f, signal, "source");
            }
        }
        float_array_ptr output = *sig_spec_blockAt(signal,
            sig_spec_findOutput(specs[i], "main"));
        sig_fillWithValue(output, audioSettings->blockSize, 1.0f);

        signal->generate(signal);

        testAssertBlockContainsValueOnly(0.0f, output);
    }
}

void test_sig_Signal_reset_keepsPorts(void) {
    struct sig_test_Amplifier* source = newAmplifier();
    struct sig_dsp_ScaleOffset* reader = sig_dsp_ScaleOffset_new(&allocator,
        context, NULL);
    connectAndAssertSuccess(source, "main", reader, "source");
    reader->parameters.scale = 3.0f;

    sig_Signal_reset(reader, context);

    TEST_ASSERT_EQUAL_PTR(source->outputs.main, reader->inputs.source);
    TEST_ASSERT_EQUAL_FLOAT(3.0f, reader->parameters.scale);
}

void test_sig_dsp_TwoOpFM_reset_keepsSineTable(void) {
    struct sig_dsp_TwoOpFM* fm = sig_dsp_TwoOpFM_new(&allocator, context, NULL);
    struct sig_Buffer* sineTable = fm->sineTable;

    sig_dsp_TwoOpFM_reset(fm, context);

    TEST_ASSERT_EQUAL_PTR(sineTable, fm->sineTable);
}

void test_sig_dsp_Comb_reset_keepsDelayLine(void) {
    struct sig_dsp_Comb* comb = sig_dsp_Comb_new(&allocator, context, NULL);
    struct sig_DelayLine* delayLine = sig_DelayLine_new(&allocator, 8, NULL);
    comb->delayLine = delayLine;

    sig_dsp_Comb_reset(comb, context);

    TEST_ASSERT_EQUAL_PTR(delayLine, comb->delayLine);
}

void test_sig_Signal_new_rejectsUnsupportedDefaultOfAudioInput(void) {
    const struct sig_spec_Port inputs[] = {
        sig_spec_INPUT(sig_test_Amplifier, gain, 0.5f)
    };
    struct sig_spec_Signal spec = sig_test_Amplifier_spec;
    spec.inputs = inputs;
    spec.numInputs = 1;
    struct sig_Status status;
    sig_Status_init(&status);
    countingAllocator_reset(0);

    TEST_ASSERT_NULL(sig_Signal_new(&countingAllocator, context, &spec,
        &status));
    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    TEST_ASSERT_EQUAL_size_t(countingAllocator_numAllocations,
        countingAllocator_numFrees);
}

void test_sig_Signal_setDefaults_restoresPorts(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_test_Amplifier* source = newAmplifier();
    struct sig_test_Amplifier* reader = newAmplifier();
    connectAndAssertSuccess(source, "main", reader, "source");
    connectAndAssertSuccess(source, "main", reader, "gain");
    reader->parameters.offset = 3.0f;

    sig_Signal_setDefaults(reader, context, &status);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    testAssertBlockContainsValueOnly(0.0f, reader->inputs.source);
    testAssertBlockContainsValueOnly(1.0f, reader->inputs.gain);
    TEST_ASSERT_EQUAL_FLOAT(0.25f, reader->parameters.offset);
}

void test_sig_Signal_silenceOutputs(void) {
    struct sig_test_Amplifier* amplifier = newAmplifier();
    amplifier->signal.generate(amplifier);

    sig_Signal_silenceOutputs(amplifier);

    testAssertBlockContainsValueOnly(0.0f, amplifier->outputs.main);
    testAssertBlockContainsValueOnly(0.0f, amplifier->outputs.inverted);
}

void test_sig_spec_findInput(void) {
    const struct sig_spec_Signal* spec = &sig_test_Amplifier_spec;

    TEST_ASSERT_EQUAL_PTR(&spec->inputs[1], sig_spec_findInput(spec, "gain"));
    TEST_ASSERT_EQUAL_PTR(&spec->inputs[2],
        sig_spec_findInput(spec, "offset"));
    TEST_ASSERT_NULL(sig_spec_findInput(spec, "main"));
}

void test_sig_spec_findOutput(void) {
    const struct sig_spec_Signal* spec = &sig_test_Amplifier_spec;

    TEST_ASSERT_EQUAL_PTR(&spec->outputs[1],
        sig_spec_findOutput(spec, "inverted"));
    TEST_ASSERT_NULL(sig_spec_findOutput(spec, "gain"));
}

void test_sig_spec_locatesPorts(void) {
    const struct sig_spec_Signal* spec = &sig_test_Amplifier_spec;
    struct sig_test_Amplifier* amplifier = newAmplifier();

    TEST_ASSERT_EQUAL_PTR(&amplifier->parameters.offset,
        sig_spec_valueAt(amplifier, sig_spec_findInput(spec, "offset")));
    TEST_ASSERT_EQUAL_PTR(&amplifier->outputs.inverted,
        sig_spec_blockAt(amplifier, sig_spec_findOutput(spec, "inverted")));
}

void test_sig_dsp_Comb_limitsDelayToDelayLine(void) {
    struct sig_dsp_Comb* comb = newComb(0.5f, 0.0f);
    comb->delayLine = sig_DelayLine_new(&allocator, 11, NULL);
    connectValueAndAssertSuccess(1.0f, comb, "delayTime");

    const float expected[25] = {[10] = 1.0f, [20] = 0.5f};
    generateAndAssertCombImpulseResponse(comb, expected);
}

void test_sig_dsp_Allpass_limitsDelayToDelayLine(void) {
    struct sig_dsp_Allpass* allpass = newAllpass(0.5f);
    allpass->delayLine = sig_DelayLine_new(&allocator, 11, NULL);
    connectValueAndAssertSuccess(1.0f, allpass, "delayTime");

    const float expected[4] = {-0.5f, 0.75f, 0.375f, 0.1875f};
    generateAndAssertAllpassImpulseResponse(allpass, expected);
}

void test_sig_dsp_SVF_band_peaksAtCutoff(void) {
    struct sig_dsp_SVF* cutoff = newSVF(1000.0f, 0.0f);
    generateAndAssertSineLevel(0.5f, 1000.0f, cutoff, cutoff->outputs.band);

    // A decade below the cutoff, the level is 0.1 / 1.01.
    struct sig_dsp_SVF* below = newSVF(1000.0f, 0.0f);
    generateAndAssertSineLevel(0.099f, 100.0f, below, below->outputs.band);
}

void test_sig_dsp_TwoOpFM_modulatorPhaseOffset(void) {
    struct sig_dsp_TwoOpFM* fm = sig_dsp_TwoOpFM_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(0.0f, fm, "frequency");
    connectValueAndAssertSuccess(0.25f, fm, "modulatorPhaseOffset");

    generateAndAssertOutput(1.0f, 1, fm, "modulator");
}

void test_sig_dsp_TwoOpFM_feedbackOffsetsModulatorPhase(void) {
    struct sig_dsp_TwoOpFM* fm = sig_dsp_TwoOpFM_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(0.0f, fm, "frequency");
    connectValueAndAssertSuccess(0.0f, fm, "index");
    connectValueAndAssertSuccess(0.25f, fm, "phaseOffset");
    connectValueAndAssertSuccess(0.25f, fm, "feedbackGain");

    // The carrier is stopped at its peak, which is 1.
    generateAndAssertOutput(1.0f, 1, fm, "modulator");
}

struct sig_dsp_DustGate* newDustGate(float density) {
    struct sig_dsp_DustGate* dustGate = sig_dsp_DustGate_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(density, dustGate, "density");
    connectValueAndAssertSuccess(0.01f, dustGate, "durationPercentage");

    return dustGate;
}

void generateAndCountGates(struct sig_dsp_DustGate* dustGate,
    size_t* numPositive, size_t* numNegative) {
    const size_t numBlocks = 10000;
    float previous = 0.0f;
    *numPositive = 0;
    *numNegative = 0;

    for (size_t block = 0; block < numBlocks; block++) {
        dustGate->signal.generate(dustGate);
        for (size_t i = 0; i < audioSettings->blockSize; i++) {
            float sample = FLOAT_ARRAY(dustGate->outputs.main)[i];
            *numPositive += sample > 0.0f && previous == 0.0f ? 1 : 0;
            *numNegative += sample < 0.0f && previous == 0.0f ? 1 : 0;
            previous = sample;
        }
    }
}

void test_sig_dsp_DustGate_densityIsGatesPerSecond(void) {
    size_t numPositive;
    size_t numNegative;

    // The gates are counted for ten seconds. The tolerance is three times the
    // square root of the expected count.
    sig_randf_seed(1);
    generateAndCountGates(newDustGate(100.0f), &numPositive, &numNegative);
    TEST_ASSERT_UINT32_WITHIN(95, 1000, numPositive);
    TEST_ASSERT_EQUAL_size_t(0, numNegative);

    generateAndCountGates(newDustGate(20.0f), &numPositive, &numNegative);
    TEST_ASSERT_UINT32_WITHIN(42, 200, numPositive);
}

void test_sig_dsp_DustGate_bipolar(void) {
    struct sig_dsp_DustGate* dustGate = newDustGate(100.0f);
    setAndAssertSuccess(dustGate, "bipolar", 1.0f);
    size_t numPositive;
    size_t numNegative;

    sig_randf_seed(1);
    generateAndCountGates(dustGate, &numPositive, &numNegative);

    TEST_ASSERT_UINT32_WITHIN(67, 500, numPositive);
    TEST_ASSERT_UINT32_WITHIN(67, 500, numNegative);
}

#define RENDER_LENGTH 480
#define MAX_OUTPUTS 8

struct sig_test_Render {
    float outputs[MAX_OUTPUTS][RENDER_LENGTH];
};

enum sig_test_ResourceType {
    SIG_TEST_RESOURCE_WAVETABLE,
    SIG_TEST_RESOURCE_WAVETABLE_BANK,
    SIG_TEST_RESOURCE_ADDITIVE_WAVETABLE_BANK,
    SIG_TEST_RESOURCE_VALUES,
    SIG_TEST_RESOURCE_DURATIONS
};

struct sig_test_Resource {
    const struct sig_spec_Signal* spec;
    size_t offset;
    enum sig_test_ResourceType type;
};

#define RESOURCE(T, member, type) \
    {&T##_spec, offsetof(struct T, member), SIG_TEST_RESOURCE_##type}

// TODO: Replace this table when specifications describe resources.
static const struct sig_test_Resource resources[] = {
    RESOURCE(sig_dsp_WavetableOscillator, wavetable, WAVETABLE),
    RESOURCE(sig_dsp_WavetableReader, wavetable, WAVETABLE),
    RESOURCE(sig_dsp_TwoOpFM, sineTable, WAVETABLE),
    RESOURCE(sig_dsp_WavetableBankOscillator, wavetables, WAVETABLE_BANK),
    RESOURCE(sig_dsp_WavetableBankReader, wavetables, WAVETABLE_BANK),
    RESOURCE(sig_dsp_AdditiveWavetableBankOscillator, wavetables,
        ADDITIVE_WAVETABLE_BANK),
    RESOURCE(sig_dsp_AdditiveWavetableBankReader, wavetables,
        ADDITIVE_WAVETABLE_BANK),
    RESOURCE(sig_dsp_List, list, VALUES),
    RESOURCE(sig_dsp_Sequencer, durations, DURATIONS),
    RESOURCE(sig_dsp_Sequencer, values, VALUES)
};

void* newResource(enum sig_test_ResourceType type) {
    const float values[3] = {1.0f, 2.0f, 3.0f};
    const float durations[3] = {0.001f, 0.002f, 0.0015f};

    switch (type) {
        case SIG_TEST_RESOURCE_WAVETABLE:
            return newSineTable(64);
        case SIG_TEST_RESOURCE_WAVETABLE_BANK:
            return newSineWavetableBank();
        case SIG_TEST_RESOURCE_ADDITIVE_WAVETABLE_BANK:
            return newSineAdditiveWavetableBank();
        case SIG_TEST_RESOURCE_VALUES:
            return newBufferFromSamples(values, 3);
        case SIG_TEST_RESOURCE_DURATIONS:
            return newBufferFromSamples(durations, 3);
    }

    return NULL;
}

void assignNewResources(void* signal) {
    const struct sig_spec_Signal* spec = ((struct sig_Signal*) signal)->spec;
    for (size_t i = 0; i < sizeof(resources) / sizeof(resources[0]); i++) {
        if (resources[i].spec == spec) {
            void* resource = newResource(resources[i].type);
            memcpy((char*) signal + resources[i].offset, &resource,
                sizeof(resource));
        }
    }
}

struct sig_Signal* newSignalWithResources(struct sig_SignalContext* context,
    const struct sig_spec_Signal* spec) {
    void* signal = sig_Signal_new(&allocator, context, spec, NULL);
    assignNewResources(signal);
    // Shorter than a render, so that the delayed samples are heard.
    sig_Signal_set(signal, "maxDelayTime", 0.005f, NULL);
    sig_Signal_prepare(signal, context, NULL);

    return (struct sig_Signal*) signal;
}

// Connects a sine wave of a different frequency to each audio input. It swings
// around the input's default value.
void renderVaryingInputs(struct sig_Signal* signal,
    struct sig_test_Render* render) {
    const struct sig_spec_Signal* spec = signal->spec;
    const size_t blockSize = signal->audioSettings->blockSize;
    for (size_t j = 0; j < spec->numInputs; j++) {
        if (spec->inputs[j].rate != SIG_SPEC_PORT_RATE_CONTROL) {
            *sig_spec_blockAt(signal, &spec->inputs[j]) = sig_AudioBlock_new(
                &allocator, signal->audioSettings, NULL);
        }
    }

    sig_randf_seed(1);
    for (size_t i = 0; i < RENDER_LENGTH; i += blockSize) {
        for (size_t j = 0; j < spec->numInputs; j++) {
            const struct sig_spec_Port* input = &spec->inputs[j];
            const float center = input->defaultValue;
            const float depth = center == 0.0f ? 0.5f : center * 0.5f;
            if (input->rate == SIG_SPEC_PORT_RATE_CONTROL) {
                continue;
            }

            float* block = FLOAT_ARRAY(*sig_spec_blockAt(signal, input));
            for (size_t k = 0; k < blockSize; k++) {
                block[k] = center +
                    depth * sinf((float) ((i + k) * (j + 3)) * 0.05f + 1.0f);
            }
        }

        signal->generate(signal);

        for (size_t j = 0; j < spec->numOutputs; j++) {
            memcpy(&render->outputs[j][i],
                FLOAT_ARRAY(*sig_spec_blockAt(signal, &spec->outputs[j])),
                blockSize * sizeof(float));
        }
    }
}

void assertRendersEqual(const struct sig_spec_Signal* spec,
    const struct sig_test_Render* expected,
    const struct sig_test_Render* actual) {
    for (size_t i = 0; i < spec->numOutputs; i++) {
        char message[128];
        snprintf(message, sizeof(message), "%s %s", spec->name,
            spec->outputs[i].name);
        TEST_ASSERT_EQUAL_FLOAT_ARRAY_MESSAGE(expected->outputs[i],
            actual->outputs[i], RENDER_LENGTH, message);
    }
}

void test_sig_dsp_vocabulary_outputDoesNotDependOnBlockSize(void) {
    struct sig_AudioSettings sampleSettings = *audioSettings;
    sampleSettings.blockSize = 1;
    struct sig_SignalContext* sampleContext = sig_SignalContext_new(&allocator,
        &sampleSettings, NULL);

    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec =
            sig_dsp_vocabulary.entries[i].spec;
        // Accumulate reads its source once per block.
        if (spec == &sig_dsp_Accumulate_spec) {
            continue;
        }

        struct sig_test_Render blocks;
        struct sig_test_Render samples;

        renderVaryingInputs(newSignalWithResources(context, spec), &blocks);
        renderVaryingInputs(newSignalWithResources(sampleContext, spec),
            &samples);

        assertRendersEqual(spec, &samples, &blocks);
    }
}

void test_sig_dsp_vocabulary_resetsEveryType(void) {
    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec =
            sig_dsp_vocabulary.entries[i].spec;
        struct sig_Signal* signal = newSignalWithResources(context, spec);
        struct sig_test_Render first;
        struct sig_test_Render second;

        renderVaryingInputs(signal, &first);
        sig_Signal_reset(signal, context);
        assignNewResources(signal);
        renderVaryingInputs(signal, &second);

        assertRendersEqual(spec, &first, &second);
    }
}

void test_sig_dsp_DustGate_reset_closesGate(void) {
    struct sig_dsp_DustGate* dustGate = sig_dsp_DustGate_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(audioSettings->sampleRate, dustGate,
        "density");
    connectValueAndAssertSuccess(1000.0f, dustGate, "durationPercentage");
    dustGate->signal.generate(dustGate);

    sig_dsp_DustGate_reset(dustGate, context);
    connectValueAndAssertSuccess(0.0f, dustGate, "density");

    dustGate->signal.generate(dustGate);
    testAssertBlockContainsValueOnly(0.0f, dustGate->outputs.main);
}

bool isSilentByDefault(const struct sig_spec_Signal* spec) {
    return spec == &sig_dsp_ConstantValue_spec ||
        spec == &sig_dsp_Dust_spec || spec == &sig_dsp_DustGate_spec ||
        spec == &sig_dsp_DelayWrite_spec ||
        // These need filters created by their own constructors.
        spec == &sig_dsp_Upsample_spec || spec == &sig_dsp_Downsample_spec;
}

void test_sig_dsp_vocabulary_makesSoundWithResources(void) {
    for (size_t i = 0; i < sig_dsp_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec =
            sig_dsp_vocabulary.entries[i].spec;
        struct sig_test_Render render;
        bool isSilent = true;

        renderVaryingInputs(newSignalWithResources(context, spec), &render);

        for (size_t j = 0; j < RENDER_LENGTH; j++) {
            isSilent = isSilent && render.outputs[0][j] == 0.0f;
        }
        TEST_ASSERT_EQUAL_MESSAGE(isSilentByDefault(spec), isSilent,
            spec->name);
    }
}

void test_sig_Signal_init_initializesUninitializedMemory(void) {
    struct sig_test_Amplifier* source = newAmplifier();
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_dsp_Comb comb;
    memset(&comb, 0xff, sizeof(comb));

    sig_Signal_init(&comb, context, &sig_dsp_Comb_spec, &status);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_NULL(comb.outputs.main);
    comb.outputs.main = source->outputs.main;
    sig_fillWithValue(comb.outputs.main, audioSettings->blockSize, 1.0f);
    comb.signal.generate(&comb);
    testAssertBlockContainsValueOnly(0.0f, comb.outputs.main);
}

void test_sig_Signal_init_rejectsUnsupportedDefaultOfAudioInput(void) {
    const struct sig_spec_Port inputs[] = {
        sig_spec_INPUT(sig_test_Amplifier, gain, 0.5f)
    };
    struct sig_spec_Signal spec = sig_test_Amplifier_spec;
    spec.inputs = inputs;
    spec.numInputs = 1;
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_test_Amplifier amplifier;

    sig_Signal_init(&amplifier, context, &spec, &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    testAssertBlockContainsValueOnly(0.0f, amplifier.inputs.gain);
}

void test_sig_Signal_reset_returnsToInitialState(void) {
    struct sig_dsp_ToggleGate* gate = sig_dsp_ToggleGate_new(&allocator,
        context, NULL);
    gate->inputs.trigger = newPulseBlock(audioSettings->blockSize, 1.0f);
    gate->signal.generate(gate);
    testAssertBlockContainsValueOnly(1.0f, gate->outputs.main);

    sig_Signal_reset(gate, context);

    gate->signal.generate(gate);
    testAssertBlockContainsValueOnly(1.0f, gate->outputs.main);
}

void test_sig_Signal_reset_ignoresSignalWithoutState(void) {
    struct sig_dsp_BinaryOp* gain = sig_dsp_Mul_new(&allocator, context, NULL);
    gain->inputs.left = context->unity->outputs.main;
    gain->signal.generate(gain);

    sig_Signal_reset(gain, context);

    gain->signal.generate(gain);
    testAssertBlockContainsValueOnly(1.0f, gain->outputs.main);
}

#define TESTED_ALLOCATOR_IMPL sig_TLSFAllocatorImpl
#define SMALL_HEAP_SIZE 16384
#define SMALL_BLOCK_SIZE 1024
#define MAX_SMALL_BLOCKS (SMALL_HEAP_SIZE / SMALL_BLOCK_SIZE)

// An array of bytes might not be aligned strictly enough for an allocator's
// heap, whereas an array of doubles is.
double smallHeapMemory[SMALL_HEAP_SIZE / sizeof(double)];

struct sig_AllocatorHeap smallHeap;

struct sig_Allocator smallAllocator = {
    .impl = &TESTED_ALLOCATOR_IMPL,
    .heap = &smallHeap
};

void initSmallAllocator(void* memory, size_t length) {
    smallHeap.memory = memory;
    smallHeap.length = length;
    smallAllocator.impl->init(&smallAllocator);
}

size_t allocateSmallBlocksUntilExhausted(void** blocks) {
    size_t numBlocks = 0;
    void* block = smallAllocator.impl->malloc(&smallAllocator,
        SMALL_BLOCK_SIZE);

    while (block != NULL) {
        TEST_ASSERT_TRUE(numBlocks < MAX_SMALL_BLOCKS);
        blocks[numBlocks] = block;
        numBlocks++;
        block = smallAllocator.impl->malloc(&smallAllocator, SMALL_BLOCK_SIZE);
    }

    return numBlocks;
}

void freeAndAssertMerges(size_t start, size_t step) {
    void* blocks[MAX_SMALL_BLOCKS];
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);
    size_t numBlocks = allocateSmallBlocksUntilExhausted(blocks);
    TEST_ASSERT_TRUE(numBlocks >= 4);

    for (size_t offset = 0; offset < step; offset++) {
        for (size_t i = offset; i < numBlocks; i += step) {
            smallAllocator.impl->free(&smallAllocator,
                blocks[(start + i) % numBlocks]);
        }
    }

    TEST_ASSERT_NOT_NULL(smallAllocator.impl->malloc(&smallAllocator,
        numBlocks / 2 * SMALL_BLOCK_SIZE));
}

void test_sig_Allocator_malloc_alignsForPointers(void) {
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);

    for (size_t size = 1; size <= 64; size++) {
        void* block = smallAllocator.impl->malloc(&smallAllocator, size);
        TEST_ASSERT_NOT_NULL(block);
        TEST_ASSERT_EQUAL_size_t(0, (uintptr_t) block % sizeof(void*));
    }
}

void test_sig_Allocator_malloc_blocksDoNotOverlap(void) {
    size_t sizes[6] = {1, 200, 7, 1024, 64, 33};
    uint8_t* blocks[6];
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);

    for (size_t i = 0; i < 6; i++) {
        blocks[i] = (uint8_t*) smallAllocator.impl->malloc(&smallAllocator,
            sizes[i]);
        TEST_ASSERT_NOT_NULL(blocks[i]);
        memset(blocks[i], (int) i + 1, sizes[i]);
    }

    // Freeing a block must not change its neighbours.
    smallAllocator.impl->free(&smallAllocator, blocks[2]);

    for (size_t i = 0; i < 6; i++) {
        if (i != 2) {
            TEST_ASSERT_EACH_EQUAL_UINT8(i + 1, blocks[i], sizes[i]);
        }
    }
}

void test_sig_Allocator_free_allowsReuse(void) {
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);

    for (size_t i = 0; i < 1000; i++) {
        void* block = smallAllocator.impl->malloc(&smallAllocator,
            SMALL_BLOCK_SIZE);
        TEST_ASSERT_NOT_NULL(block);
        smallAllocator.impl->free(&smallAllocator, block);
    }
}

void test_sig_Allocator_free_mergesAdjacentBlocks(void) {
    freeAndAssertMerges(0, 1);
}

void test_sig_Allocator_free_mergesBlocksFreedOutOfOrder(void) {
    freeAndAssertMerges(3, 1);
    freeAndAssertMerges(0, 2);
    freeAndAssertMerges(1, 3);
}

void test_sig_Allocator_free_ignoresNULL(void) {
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);
    smallAllocator.impl->free(&smallAllocator, NULL);
    TEST_ASSERT_NOT_NULL(smallAllocator.impl->malloc(&smallAllocator,
        SMALL_BLOCK_SIZE));
}

void test_sig_Allocator_malloc_exhausted(void) {
    void* blocks[MAX_SMALL_BLOCKS];
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);
    size_t numBlocks = allocateSmallBlocksUntilExhausted(blocks);
    TEST_ASSERT_TRUE(numBlocks > 0);

    smallAllocator.impl->free(&smallAllocator, blocks[numBlocks / 2]);
    TEST_ASSERT_NOT_NULL(smallAllocator.impl->malloc(&smallAllocator,
        SMALL_BLOCK_SIZE));
}

void test_sig_Allocator_malloc_largerThanHeap(void) {
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);

    TEST_ASSERT_NULL(smallAllocator.impl->malloc(&smallAllocator,
        SMALL_HEAP_SIZE));
    TEST_ASSERT_NULL(smallAllocator.impl->malloc(&smallAllocator,
        SIZE_MAX / 2));
    TEST_ASSERT_NULL(smallAllocator.impl->malloc(&smallAllocator, SIZE_MAX));
    TEST_ASSERT_NOT_NULL(smallAllocator.impl->malloc(&smallAllocator,
        SMALL_BLOCK_SIZE));
}

void test_sig_Allocator_init_freesWholeHeap(void) {
    void* blocks[MAX_SMALL_BLOCKS];
    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);
    size_t numBlocks = allocateSmallBlocksUntilExhausted(blocks);

    initSmallAllocator(smallHeapMemory, SMALL_HEAP_SIZE);
    TEST_ASSERT_EQUAL_size_t(numBlocks,
        allocateSmallBlocksUntilExhausted(blocks));
}

void test_sig_Allocator_init_heapTooSmall(void) {
    uint8_t* memory = (uint8_t*) smallHeapMemory;
    size_t lengths[3] = {0, 8, 64};

    for (size_t i = 0; i < 3; i++) {
        memset(memory, 0xA5, SMALL_HEAP_SIZE);
        initSmallAllocator(memory, lengths[i]);

        TEST_ASSERT_EQUAL_size_t(0, smallHeap.length);
        TEST_ASSERT_NULL(smallAllocator.impl->malloc(&smallAllocator, 1));
        TEST_ASSERT_EACH_EQUAL_UINT8(0xA5, memory + lengths[i],
            SMALL_HEAP_SIZE - lengths[i]);
    }
}

void test_sig_TLSFAllocator_init_noRoomForBlocks(void) {
    initSmallAllocator(smallHeapMemory, tlsf_size());
    TEST_ASSERT_EQUAL_size_t(0, smallHeap.length);
    TEST_ASSERT_NULL(smallAllocator.impl->malloc(&smallAllocator, 1));
}

void test_sig_TLSFAllocator_init_misalignedHeap(void) {
    initSmallAllocator((uint8_t*) smallHeapMemory + 1, SMALL_HEAP_SIZE - 1);
    TEST_ASSERT_EQUAL_size_t(0, smallHeap.length);
    TEST_ASSERT_NULL(smallAllocator.impl->malloc(&smallAllocator, 1));
}

// The constructors and destructors of the objects that Signals depend on, with
// arguments that are chosen so that each allocates everything it can.
void* newRandom(struct sig_Allocator* allocator, struct sig_Status* status) {
    return sig_Random_new(allocator, 1, status);
}

void* newList(struct sig_Allocator* allocator, struct sig_Status* status) {
    return sig_List_new(allocator, 4, status);
}

void destroyList(struct sig_Allocator* allocator, void* object) {
    sig_List_destroy(allocator, (struct sig_List*) object);
}

void* newAudioSettings(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_AudioSettings_new(allocator, status);
}

void* newSignalContext(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_SignalContext_new(allocator, audioSettings, status);
}

void destroySignalContext(struct sig_Allocator* allocator, void* object) {
    sig_SignalContext_destroy(allocator, (struct sig_SignalContext*) object);
}

void* newOversampledContext(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_SignalContext_newOversampled(allocator, context, 4, status);
}

void destroyOversampledContext(struct sig_Allocator* allocator,
    void* object) {
    sig_SignalContext_destroyOversampled(allocator,
        (struct sig_SignalContext*) object);
}

void* newBuffer(struct sig_Allocator* allocator, struct sig_Status* status) {
    return sig_Buffer_new(allocator, 16, status);
}

void destroyBuffer(struct sig_Allocator* allocator, void* object) {
    sig_Buffer_destroy(allocator, (struct sig_Buffer*) object);
}

void* newBufferView(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_BufferView_new(allocator, context->oneSampleDelayLine->buffer,
        0, 1, status);
}

void* newFFT(struct sig_Allocator* allocator, struct sig_Status* status) {
    return sig_FFT_new(allocator, 16, status);
}

void destroyFFT(struct sig_Allocator* allocator, void* object) {
    sig_FFT_destroy(allocator, (struct sig_FFT*) object);
}

void* newWavetableBank(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_WavetableBank_new(allocator, 3, 16, status);
}

void destroyWavetableBank(struct sig_Allocator* allocator, void* object) {
    sig_WavetableBank_destroy(allocator, (struct sig_WavetableBank*) object);
}

void* newAdditiveWavetableBank(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    struct sig_WaveformShape shapes[2] = {
        sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SAW],
        sig_STANDARD_WAVEFORMS[sig_StandardWaveform_SINE]
    };

    return sig_AdditiveWavetableBank_new(allocator, shapes, 2, 2, 16, 20.0f,
        20000.0f, sig_HarmonicTaper_NONE, status);
}

void destroyAdditiveWavetableBank(struct sig_Allocator* allocator,
    void* object) {
    sig_AdditiveWavetableBank_destroy(allocator,
        (struct sig_AdditiveWavetableBank*) object);
}

void* newSamples(struct sig_Allocator* allocator, struct sig_Status* status) {
    return sig_samples_new(allocator, 16, status);
}

void* newAudioBlock(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_AudioBlock_new(allocator, audioSettings, status);
}

void* newAudioBlockWithValue(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_AudioBlock_newWithValue(allocator, audioSettings, 1.0f, status);
}

void* newSilentAudioBlock(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_AudioBlock_newSilent(allocator, audioSettings, status);
}

void* newDelayLine(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_DelayLine_new(allocator, 16, status);
}

void destroyDelayLine(struct sig_Allocator* allocator, void* object) {
    sig_DelayLine_destroy(allocator, (struct sig_DelayLine*) object);
}

void* newDelayLineSeconds(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_DelayLine_newSeconds(allocator, audioSettings, 0.01f, status);
}

void* newDelayLineWithTransferredBuffer(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_DelayLine_newWithTransferredBuffer(allocator,
        context->oneSampleDelayLine->buffer, status);
}

void* newSignalListEvaluator(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    struct sig_List signalList;

    return sig_SignalListEvaluator_new(allocator, &signalList, status);
}

void* newConstantValue(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_dsp_ConstantValue_new(allocator, context, 1.0f, status);
}

void destroyConstantValue(struct sig_Allocator* allocator, void* object) {
    sig_dsp_ConstantValue_destroy(allocator,
        (struct sig_dsp_ConstantValue*) object);
}

void* newTwoOpFMWithStatus(struct sig_Allocator* allocator,
    struct sig_Status* status) {
    return sig_dsp_TwoOpFM_new(allocator, context, status);
}

void destroyTwoOpFM(struct sig_Allocator* allocator, void* object) {
    sig_dsp_TwoOpFM_destroy(allocator, (struct sig_dsp_TwoOpFM*) object);
}

void freeObject(struct sig_Allocator* allocator, void* object) {
    allocator->impl->free(allocator, object);
}

struct ConstructorTest {
    const char* name;
    void* (*construct)(struct sig_Allocator* allocator,
        struct sig_Status* status);
    void (*destroy)(struct sig_Allocator* allocator, void* object);
    size_t numAllocations;
};

const struct ConstructorTest constructorTests[] = {
    {"Random", newRandom, freeObject, 1},
    {"List", newList, destroyList, 2},
    {"AudioSettings", newAudioSettings, freeObject, 1},
    // The context, one for the empty buffer, three for the delay line, and two
    // for each of the four constant values.
    {"SignalContext", newSignalContext, destroySignalContext, 13},
    {"SignalContext oversampled", newOversampledContext,
        destroyOversampledContext, 14},
    {"Buffer", newBuffer, destroyBuffer, 2},
    {"BufferView", newBufferView, freeObject, 1},
    {"FFT", newFFT, destroyFFT, 3},
    // The bank, its array, and two for each of the three buffers.
    {"WavetableBank", newWavetableBank, destroyWavetableBank, 8},
    // The bank, its shapes, its array, six for each of the two levels, and
    // four that are freed again: an FFT and an array of samples.
    {"AdditiveWavetableBank", newAdditiveWavetableBank,
        destroyAdditiveWavetableBank, 19},
    {"samples", newSamples, freeObject, 1},
    {"AudioBlock", newAudioBlock, freeObject, 1},
    {"AudioBlock with value", newAudioBlockWithValue, freeObject, 1},
    {"AudioBlock silent", newSilentAudioBlock, freeObject, 1},
    {"DelayLine", newDelayLine, destroyDelayLine, 3},
    {"DelayLine seconds", newDelayLineSeconds, destroyDelayLine, 3},
    {"DelayLine with buffer", newDelayLineWithTransferredBuffer, freeObject,
        1},
    {"SignalListEvaluator", newSignalListEvaluator, freeObject, 1},
    {"ConstantValue", newConstantValue, destroyConstantValue, 2},
    // The Signal, its four outputs, and two for its sine table.
    {"TwoOpFM", newTwoOpFMWithStatus, destroyTwoOpFM, 7}
};

#define NUM_CONSTRUCTOR_TESTS \
    (sizeof(constructorTests) / sizeof(constructorTests[0]))

void test_constructors_reportSuccess(void) {
    for (size_t i = 0; i < NUM_CONSTRUCTOR_TESTS; i++) {
        const struct ConstructorTest* test = &constructorTests[i];
        struct sig_Status status;
        sig_Status_init(&status);
        countingAllocator_reset(0);

        void* object = test->construct(&countingAllocator, &status);
        TEST_ASSERT_NOT_NULL_MESSAGE(object, test->name);
        TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result,
            test->name);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(test->numAllocations,
            countingAllocator_numAllocations, test->name);

        test->destroy(&countingAllocator, object);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(test->numAllocations,
            countingAllocator_numFrees, test->name);
    }
}

void test_constructors_reportFailedAllocations(void) {
    for (size_t i = 0; i < NUM_CONSTRUCTOR_TESTS; i++) {
        const struct ConstructorTest* test = &constructorTests[i];

        for (size_t j = 1; j <= test->numAllocations; j++) {
            struct sig_Status status;
            sig_Status_init(&status);
            countingAllocator_reset(j);

            TEST_ASSERT_NULL_MESSAGE(test->construct(&countingAllocator,
                &status), test->name);
            TEST_ASSERT_EQUAL_MESSAGE(SIG_ERROR_OUT_OF_MEMORY, status.result,
                test->name);
            TEST_ASSERT_EQUAL_size_t_MESSAGE(countingAllocator_numAllocations,
                countingAllocator_numFrees, test->name);

            // Without a status.
            countingAllocator_reset(j);
            TEST_ASSERT_NULL_MESSAGE(test->construct(&countingAllocator, NULL),
                test->name);
            TEST_ASSERT_EQUAL_size_t_MESSAGE(countingAllocator_numAllocations,
                countingAllocator_numFrees, test->name);
        }
    }
}

void test_constructors_acceptEmptyObjects(void) {
    struct sig_Status status;

    sig_Status_init(&status);
    struct sig_Buffer* buffer = sig_Buffer_new(&allocator, 0, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_size_t(0, buffer->length);
    sig_Buffer_destroy(&allocator, buffer);

    sig_Status_init(&status);
    struct sig_List* list = sig_List_new(&allocator, 0, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_size_t(0, list->capacity);
    sig_List_destroy(&allocator, list);

    sig_Status_init(&status);
    struct sig_WavetableBank* bank = sig_WavetableBank_new(&allocator, 0, 16,
        &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_size_t(0, bank->length);
    sig_WavetableBank_destroy(&allocator, bank);
}

void test_sig_BufferView_new_rejectsInvalidRange(void) {
    struct sig_Buffer* buffer = sig_Buffer_new(&allocator, 8, NULL);
    size_t ranges[3][2] = {{0, 9}, {4, 5}, {9, 1}};

    for (size_t i = 0; i < 3; i++) {
        struct sig_Status status;
        sig_Status_init(&status);
        TEST_ASSERT_NULL(sig_BufferView_new(&allocator, buffer, ranges[i][0],
            ranges[i][1], &status));
        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    }

    sig_Buffer_destroy(&allocator, buffer);
}

void test_sig_Status_reportResult_keepsFirstError(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    sig_Status_reportResult(&status, SIG_RESULT_SUCCESS);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);

    sig_Status_reportResult(&status, SIG_ERROR_OUT_OF_MEMORY);
    sig_Status_reportResult(&status, SIG_RESULT_SUCCESS);
    TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);

    sig_Status_reportResult(&status, SIG_ERROR_INVALID_ARGUMENT);
    TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);

    sig_Status_reset(&status);
    sig_Status_reportResult(&status, SIG_RESULT_SUCCESS);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
}

const struct sig_spec_Signal* const delaySpecs[] = {
    &sig_dsp_Delay_spec,
    &sig_dsp_Comb_spec,
    &sig_dsp_Allpass_spec,
    &sig_dsp_Chorus_spec
};

#define NUM_DELAY_SPECS (sizeof(delaySpecs) / sizeof(delaySpecs[0]))

// A delay line, its buffer, and the buffer's samples.
#define NUM_DELAY_LINE_ALLOCATIONS 3

void test_sig_Signal_prepare_usesContextAllocator(void) {
    context->allocator = &countingAllocator;

    for (size_t i = 0; i < NUM_DELAY_SPECS; i++) {
        const char* name = delaySpecs[i]->name;
        struct sig_Status status;
        sig_Status_init(&status);
        countingAllocator_reset(0);
        void* signal = sig_Signal_new(&allocator, context, delaySpecs[i],
            NULL);

        sig_Signal_prepare(signal, context, &status);
        TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result, name);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(NUM_DELAY_LINE_ALLOCATIONS,
            countingAllocator_numAllocations, name);

        sig_Signal_destroy(&allocator, signal);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(NUM_DELAY_LINE_ALLOCATIONS,
            countingAllocator_numFrees, name);
    }
}

void test_sig_Signal_prepare_replacesDelayLine(void) {
    context->allocator = &countingAllocator;
    countingAllocator_reset(0);
    struct sig_dsp_Comb* comb = newComb(0.0f, 0.0f);
    connectValueAndAssertSuccess(20.0f / audioSettings->sampleRate, comb,
        "delayTime");
    setAndAssertSuccess(comb, "maxDelayTime",
        20.0f / audioSettings->sampleRate);

    sig_Signal_prepare(comb, context, NULL);

    TEST_ASSERT_EQUAL_size_t(NUM_DELAY_LINE_ALLOCATIONS,
        countingAllocator_numFrees);
    const float expected[25] = {[20] = 1.0f};
    generateAndAssertCombImpulseResponse(comb, expected);
}

void test_sig_Signal_prepare_reportsFailedAllocations(void) {
    context->allocator = &countingAllocator;

    for (size_t i = 1; i <= NUM_DELAY_LINE_ALLOCATIONS; i++) {
        struct sig_Status status;
        sig_Status_init(&status);
        countingAllocator_reset(i);
        struct sig_Signal* signal = sig_Signal_new(&allocator, context,
            &sig_dsp_Delay_spec, NULL);

        sig_Signal_prepare(signal, context, &status);

        TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
        signal->generate(signal);
        sig_Signal_destroy(&allocator, signal);
        TEST_ASSERT_EQUAL_size_t(countingAllocator_numAllocations,
            countingAllocator_numFrees);
    }
}

void test_sig_Signal_prepare_rejectsInvalidMaxDelayTime(void) {
    const float maxDelayTimes[3] = {-0.1f, NAN, INFINITY};

    for (size_t i = 0; i < 3; i++) {
        struct sig_Status status;
        sig_Status_init(&status);
        struct sig_dsp_Delay* delay = sig_dsp_Delay_new(&allocator, context,
            NULL);
        delay->parameters.maxDelayTime = maxDelayTimes[i];

        sig_Signal_prepare(delay, context, &status);

        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    }
}

void test_sig_prepareSignals_preparesEverySignal(void) {
    void* storage[3];
    struct sig_List signals;
    sig_List_init(&signals, storage, 3);
    struct sig_dsp_Comb* comb = newComb(0.0f, 0.0f);
    struct sig_dsp_Allpass* allpass = newAllpass(0.5f);
    sig_List_append(&signals, comb, NULL);
    sig_List_append(&signals, sig_dsp_Mul_new(&allocator, context, NULL),
        NULL);
    sig_List_append(&signals, allpass, NULL);
    connectValueAndAssertSuccess(20.0f / audioSettings->sampleRate, comb,
        "delayTime");
    comb->parameters.maxDelayTime = 20.0f / audioSettings->sampleRate;
    connectValueAndAssertSuccess(20.0f / audioSettings->sampleRate, allpass,
        "delayTime");
    allpass->parameters.maxDelayTime = 20.0f / audioSettings->sampleRate;
    struct sig_Status status;
    sig_Status_init(&status);

    sig_prepareSignals(&signals, context, &status);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    const float expected[25] = {[20] = 1.0f};
    generateAndAssertCombImpulseResponse(comb, expected);
    allpass->inputs.source = comb->inputs.source;
    allpass->signal.generate(allpass);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.75f,
        FLOAT_ARRAY(allpass->outputs.main)[20]);
}

void test_sig_prepareSignals_reportsMissingSignal(void) {
    void* storage[1] = {NULL};
    struct sig_List signals;
    sig_List_init(&signals, storage, 1);
    sig_List_append(&signals, NULL, NULL);
    struct sig_Status status;
    sig_Status_init(&status);

    sig_prepareSignals(&signals, context, &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
}

struct MemoryHost {
    struct sig_MemoryRequest lastRequest;
    const void* placedSignal;
    struct sig_Allocator* placedAllocator;
};

// Places one Signal's memory with its own allocator.
struct sig_Allocator* placeSignal(void* hostData,
    const struct sig_MemoryRequest* request) {
    struct MemoryHost* host = (struct MemoryHost*) hostData;
    host->lastRequest = *request;

    return (const void*) request->signal == host->placedSignal ?
        host->placedAllocator : &allocator;
}

void useMemoryHost(struct MemoryHost* host) {
    context->chooseAllocator = placeSignal;
    context->hostData = host;
}

void test_sig_Signal_prepare_describesMemoryRequest(void) {
    for (size_t i = 0; i < NUM_DELAY_SPECS; i++) {
        const char* name = delaySpecs[i]->name;
        void* signal = sig_Signal_new(&allocator, context, delaySpecs[i],
            NULL);
        struct MemoryHost host = {
            .placedSignal = signal,
            .placedAllocator = &countingAllocator
        };
        useMemoryHost(&host);
        countingAllocator_reset(0);

        sig_Signal_prepare(signal, context, NULL);

        TEST_ASSERT_EQUAL_PTR_MESSAGE(signal, host.lastRequest.signal, name);
        TEST_ASSERT_EQUAL_STRING_MESSAGE("delayLine", host.lastRequest.name,
            name);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(NUM_DELAY_LINE_ALLOCATIONS,
            countingAllocator_numAllocations, name);
        TEST_ASSERT_EQUAL_size_t_MESSAGE(countingAllocator_numBytes,
            host.lastRequest.size, name);
    }
}

void test_sig_Signal_prepare_usesChosenAllocator(void) {
    struct sig_dsp_Delay* placed = sig_dsp_Delay_new(&allocator, context,
        NULL);
    struct sig_dsp_Delay* other = sig_dsp_Delay_new(&allocator, context,
        NULL);
    struct MemoryHost host = {
        .placedSignal = placed,
        .placedAllocator = &countingAllocator
    };
    useMemoryHost(&host);
    countingAllocator_reset(0);

    sig_Signal_prepare(other, context, NULL);
    TEST_ASSERT_EQUAL_size_t(0, countingAllocator_numAllocations);

    sig_Signal_prepare(placed, context, NULL);
    TEST_ASSERT_EQUAL_size_t(NUM_DELAY_LINE_ALLOCATIONS,
        countingAllocator_numAllocations);
}

void test_sig_Signal_prepare_freesWithPreviousAllocator(void) {
    struct sig_dsp_Delay* delay = sig_dsp_Delay_new(&allocator, context,
        NULL);
    struct MemoryHost host = {
        .placedSignal = delay,
        .placedAllocator = &countingAllocator
    };
    useMemoryHost(&host);
    countingAllocator_reset(0);
    sig_Signal_prepare(delay, context, NULL);

    host.placedAllocator = &allocator;
    sig_Signal_prepare(delay, context, NULL);

    TEST_ASSERT_EQUAL_size_t(NUM_DELAY_LINE_ALLOCATIONS,
        countingAllocator_numAllocations);
    TEST_ASSERT_EQUAL_size_t(NUM_DELAY_LINE_ALLOCATIONS,
        countingAllocator_numFrees);
}

void test_sig_Signal_prepare_reportsRefusedRequest(void) {
    struct sig_Status status;
    sig_Status_init(&status);
    struct sig_dsp_Delay* delay = sig_dsp_Delay_new(&allocator, context,
        NULL);
    struct MemoryHost host = {.placedSignal = delay};
    useMemoryHost(&host);

    sig_Signal_prepare(delay, context, &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
    delay->signal.generate(delay);
}

void test_sig_SignalContext_newOversampled_sharesMemoryPlacement(void) {
    struct sig_SignalContext* oversampled;
    context->allocator = &countingAllocator;
    oversampled = sig_SignalContext_newOversampled(&allocator, context, 2,
        NULL);
    TEST_ASSERT_EQUAL_PTR(&countingAllocator, oversampled->allocator);

    struct sig_dsp_Delay* delay = sig_dsp_Delay_new(&allocator, context,
        NULL);
    struct MemoryHost host = {.placedAllocator = &countingAllocator};
    useMemoryHost(&host);
    oversampled = sig_SignalContext_newOversampled(&allocator, context, 2,
        NULL);
    sig_Signal_prepare(delay, oversampled, NULL);
    TEST_ASSERT_EQUAL_PTR(delay, host.lastRequest.signal);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_sig_fastMod1f);
    RUN_TEST(test_sig_fastMod1f_staysBelowOne);
    RUN_TEST(test_sig_flooredfmodf);
    RUN_TEST(test_sig_clamp);
    RUN_TEST(test_sig_linearMap_zeroSourceRange);
    RUN_TEST(test_sig_linearMap_identity);
    RUN_TEST(test_sig_linearMap_scaling);
    RUN_TEST(test_sig_linearMap_offset);
    RUN_TEST(test_sig_linearMap_inverted);
    RUN_TEST(test_sig_linearMap_negativeRange);
    RUN_TEST(test_sig_linearMap_bothNegative);
    RUN_TEST(test_sig_linearMap_clampedBelow);
    RUN_TEST(test_sig_linearMap_clampedAbove);
    RUN_TEST(test_sig_linearMap_reversedSourceRange);
    RUN_TEST(test_sig_linearMap_zeroTargetRange);
    RUN_TEST(test_sig_unipolarToUint12);
    RUN_TEST(test_sig_bipolarToUint12);
    RUN_TEST(test_sig_bipolarToInvUint12);
    RUN_TEST(test_sig_randf);
    RUN_TEST(test_sig_randf_seed);
    RUN_TEST(test_sig_Random_withinRange);
    RUN_TEST(test_sig_Random_mean);
    RUN_TEST(test_sig_Random_reproducibility);
    RUN_TEST(test_sig_Random_independence);
    RUN_TEST(test_sig_List_insert_atStart);
    RUN_TEST(test_sig_List_insert_inMiddle);
    RUN_TEST(test_sig_List_remove_first);
    RUN_TEST(test_sig_List_remove_fromMiddle);
    RUN_TEST(test_sig_midiToFreq);
    RUN_TEST(test_sig_freqToMidi);
    RUN_TEST(test_sig_sig_linearToFreq);
    RUN_TEST(test_sig_sig_freqToLinear);
    RUN_TEST(test_sig_fillWithValue);
    RUN_TEST(test_sig_fillWithSilence);
    RUN_TEST(test_sig_AudioSettings_new);
    RUN_TEST(test_sig_MALLOC_acceptsAddressOfAllocator);
    RUN_TEST(test_sig_samplesToSeconds);
    RUN_TEST(test_sig_AudioBlock_newWithValue);
    RUN_TEST(test_sig_interpolate_linear_wrapsAtEnd);
    RUN_TEST(test_sig_osc_Wavetable_negativePhaseStaysWithinTable);
    RUN_TEST(test_sig_osc_Oscillator_normalizedPhase);
    RUN_TEST(test_sig_osc_Oscillator_phaseIncrement);
    RUN_TEST(test_sig_FFT_forward);
    RUN_TEST(test_sig_FFT_forward_shortLengths);
    RUN_TEST(test_sig_FFT_inverse);
    RUN_TEST(test_sig_FFT_matchesDirectTransform);
    RUN_TEST(test_sig_FFT_rejectsInvalidLengths);
    RUN_TEST(test_sig_waveform_harmonicGain);
    RUN_TEST(test_sig_waveform_harmonicTaper);
    RUN_TEST(test_sig_STANDARD_WAVEFORMS);
    RUN_TEST(test_sig_waveform_sinePhaseTriangle);
    RUN_TEST(test_sig_waveform_sinePhaseSaw);
    RUN_TEST(test_sig_waveform_sinePhaseHarmonicGain);
    RUN_TEST(test_sig_SINE_PHASE_WAVEFORMS);
    RUN_TEST(test_sig_Buffer_fillWithHarmonics_matchesWaveforms);
    RUN_TEST(test_sig_Buffer_fillWithHarmonics_matchesSinePhaseWaveforms);
    RUN_TEST(test_sig_Buffer_fillWithHarmonics_limitsHarmonics);
    RUN_TEST(test_sig_Buffer_fillWithHarmonics_lanczosLimitsOvershoot);
    RUN_TEST(test_sig_Buffer_fillWithHarmonics_isBandlimited);
    RUN_TEST(test_sig_WavetableBank_readLinearAtPhase_wrapsTableIndex);
    RUN_TEST(test_sig_WavetableBank_init);
    RUN_TEST(test_sig_osc_WavetableBank_tableIndexIsCyclic);
    RUN_TEST(test_sig_osc_WavetableBank_tableIndex);
    RUN_TEST(test_sig_AdditiveWavetableBank_harmonicsStayBelowMax);
    RUN_TEST(test_sig_AdditiveWavetableBank_rejectsInvalidTableLength);
    RUN_TEST(test_sig_AdditiveWavetableBank_init);
    RUN_TEST(test_sig_AdditiveWavetableBank_customShapes);
    RUN_TEST(test_sig_AdditiveWavetableBank_tapersEachLevel);
    RUN_TEST(test_sig_AdditiveWavetableBank_levelForFrequency);
    RUN_TEST(test_sig_AdditiveWavetableBank_readLinearAtPhase);
    RUN_TEST(test_sig_osc_AdditiveWavetableBank_sine);
    RUN_TEST(test_sig_osc_AdditiveWavetableBank_aliasesLess);
    RUN_TEST(test_sig_osc_AdditiveWavetableBank_tableIndexIsCyclic);
    RUN_TEST(test_sig_dsp_AdditiveWavetableBankOscillator);
    RUN_TEST(test_sig_Buffer);
    RUN_TEST(test_sig_BufferView);
    RUN_TEST(test_sig_mix_linearXFade);
    RUN_TEST(test_sig_DelayLine_linearComb_fractionalDelay);
    RUN_TEST(test_sig_DelayLine_linearComb_feedback);
    RUN_TEST(test_sig_DelayLine_cubicReadAt_interpolatesSamples);
    RUN_TEST(test_sig_DelayLine_cubicReadAt_doesNotReadOldestForShortDelays);
    RUN_TEST(test_sig_DelayLine_cubicReadAt_doesNotReadNewestForLongDelays);
    RUN_TEST(test_sig_DelayLine_linearReadAt_doesNotReadOldestForShortDelays);
    RUN_TEST(test_sig_DelayLine_allpassReadAt_doesNotReadOldestForShortDelays);
    RUN_TEST(test_sig_DelayLine_readAt_doesNotReadOldestWithoutDelay);
    RUN_TEST(test_sig_dsp_Value);
    RUN_TEST(test_sig_dsp_ConstantValue);
    RUN_TEST(test_sig_dsp_TimedTriggerCounter);
    RUN_TEST(test_sig_dsp_Mul);
    RUN_TEST(test_sig_dsp_SineOscillator);
    RUN_TEST(test_sig_dsp_SineOscillator_accumulatesPhase);
    RUN_TEST(test_sig_dsp_SineOscillator_phaseWrapsAt2PI);
    RUN_TEST(test_test_sig_dsp_SineOscillator_isOffset);
    RUN_TEST(test_sig_dsp_Dust);
    RUN_TEST(test_sig_dsp_Dust_new_generatesOneImpulsePerSecond);
    RUN_TEST(test_sig_dsp_Dust_becomesSilentAtZeroDensity);
    RUN_TEST(test_sig_dsp_Dust_changesToBipolar);
    RUN_TEST(test_sig_dsp_Dust_changesToUnipolar);
    RUN_TEST(test_sig_dsp_ClockDetector_square);
    RUN_TEST(test_sig_dsp_ClockDetector_sine);
    RUN_TEST(test_sig_dsp_ClockDetector_slowDown);
    RUN_TEST(test_sig_dsp_ClockDetector_stop);
    RUN_TEST(test_sig_dsp_TimedGate_unipolar);
    RUN_TEST(test_sig_dsp_TimedGate_resetOnTrigger);
    RUN_TEST(test_sig_dsp_TimedGate_bipolar);
    RUN_TEST(test_sig_dsp_TimedGate_unipolarIgnoresNegativeTriggers);
    RUN_TEST(test_sig_dsp_TimedGate_extendsOpenGateWithoutReset);
    RUN_TEST(test_sig_dsp_TimedGate_readsDurationAtEachTrigger);
    RUN_TEST(test_sig_dsp_DustGate_destroy_keepsSharedUnity);
    RUN_TEST(test_sig_dsp_DustGate_new_isUnipolar);
    RUN_TEST(test_sig_dsp_DustGate_gateLengthIsPercentageOfMeanInterval);
    RUN_TEST(test_sig_dsp_List_wrapping);
    RUN_TEST(test_sig_dsp_List_noNormalization);
    RUN_TEST(test_sig_dsp_List_clamping);
    RUN_TEST(test_sig_dsp_List_interpolation);
    RUN_TEST(test_sig_dsp_List_noList);
    RUN_TEST(test_sig_dsp_DCBlock_AC);
    RUN_TEST(test_sig_dsp_DCBlock_DC);
    RUN_TEST(test_sig_shape_softClip);
    RUN_TEST(test_sig_dsp_SoftClip);
    RUN_TEST(test_sig_filter_svf_shapes);
    RUN_TEST(test_sig_filter_SVF_generate);
    RUN_TEST(test_sig_filter_SVF_calculateCoefficients_atHalfSampleRate);
    RUN_TEST(test_sig_dsp_SVF_lowPass);
    RUN_TEST(test_sig_dsp_SVF_lowPass_blocksHighFrequency);
    RUN_TEST(test_sig_dsp_SVF_highPass);
    RUN_TEST(test_sig_dsp_SVF_highPass_passesHighFrequency);
    RUN_TEST(test_sig_dsp_SVF_bandPass);
    RUN_TEST(test_sig_dsp_SVF_notch);
    RUN_TEST(test_sig_dsp_SVF_allPass);
    RUN_TEST(test_sig_dsp_SVF_peak);
    RUN_TEST(test_sig_dsp_SVF_resonance);
    RUN_TEST(test_sig_dsp_SVF_highResonanceIsStable);
    RUN_TEST(test_sig_dsp_SVF_maxResonanceIsStable);
    RUN_TEST(test_sig_dsp_SVFLowPass);
    RUN_TEST(test_sig_filter_Ladder_generate);
    RUN_TEST(test_sig_filter_Ladder_calcStageInput);
    RUN_TEST(test_sig_filter_Ladder_calcStages);
    RUN_TEST(test_sig_dsp_Ladder_outputs);
    RUN_TEST(test_sig_osc_RatioPhasor_locksToWholeRatio);
    RUN_TEST(test_sig_osc_RatioPhasor_locksAcrossReferenceCycles);
    RUN_TEST(test_sig_osc_RatioPhasor_locksWhenTransposedByOctaves);
    RUN_TEST(test_sig_osc_RatioPhasor_locksToBackwardReference);
    RUN_TEST(test_sig_osc_RatioPhasor_followReference);
    RUN_TEST(test_sig_osc_RatioPhasor_glidesAfterRatioChange);
    RUN_TEST(test_sig_osc_RatioPhasor_followsWithoutLocking);
    RUN_TEST(test_sig_osc_RatioPhasor_followsFractionalTransposition);
    RUN_TEST(test_sig_osc_RatioPhasor_followsDenominatorBelowOne);
    RUN_TEST(test_sig_osc_RatioPhasor_realignsAfterDenominatorChange);
    RUN_TEST(test_sig_osc_RatioPhasor_followsRatioChangesWithinABlock);
    RUN_TEST(test_sig_osc_RatioPhasor_isAccurateWithoutLocking);
    RUN_TEST(test_sig_osc_RatioPhasor_limitsFrequency);
    RUN_TEST(test_sig_osc_RatioPhasor_limitsToNyquistByDefault);
    RUN_TEST(test_sig_osc_PeakFrequency_measuresPhaseRate);
    RUN_TEST(test_sig_osc_PeakFrequency_holdsAndReleasesPeak);
    RUN_TEST(test_sig_detent);
    RUN_TEST(test_sig_dsp_Detent);
    RUN_TEST(test_sig_dsp_Phasor);
    RUN_TEST(test_sig_dsp_Phasor_isAccurateAtLowFrequencies);
    RUN_TEST(test_sig_dsp_Phasor_runsBackward);
    RUN_TEST(test_sig_dsp_RatioPhasor);
    RUN_TEST(test_sig_dsp_RatioPhasor_transposesByOctaves);
    RUN_TEST(test_sig_dsp_RatioPhasor_limitsFrequency);
    RUN_TEST(test_sig_dsp_RatioPhasor_limitsToHalfSampleRateByDefault);
    RUN_TEST(test_sig_dsp_WavetableReader);
    RUN_TEST(test_sig_dsp_AdditiveWavetableBankReader);
    RUN_TEST(test_sig_dsp_AdditiveWavetableBankReader_holdsPeak);
    RUN_TEST(test_sig_dsp_RatioPhasor_phaseModulationHasNoDC);
    RUN_TEST(test_sig_dsp_WavetableBankReader);
    RUN_TEST(test_sig_osc_ClockPhasor_followsPulses);
    RUN_TEST(test_sig_osc_ClockPhasor_spreadsCorrection);
    RUN_TEST(test_sig_osc_ClockPhasor_slowsWithoutJumping);
    RUN_TEST(test_sig_osc_ClockPhasor_keepsFrequencyWhenPulsesStop);
    RUN_TEST(test_sig_osc_ClockPhasor_followsSlowClock);
    RUN_TEST(test_sig_osc_ClockPhasor_followsVerySlowClock);
    RUN_TEST(test_sig_dsp_ClockPhasor);
    RUN_TEST(test_sig_dsp_Sequencer_stepsInOrder);
    RUN_TEST(test_sig_dsp_Sequencer_stepDuration);
    RUN_TEST(test_sig_dsp_Sequencer_looping);
    RUN_TEST(test_sig_dsp_Sequencer_noLoop);
    RUN_TEST(test_sig_dsp_Sequencer_holdLastValue);
    RUN_TEST(test_sig_dsp_Sequencer_resetOnNext);
    RUN_TEST(test_sig_dsp_Sequencer_indexOutput);
    RUN_TEST(test_sig_dsp_Sequencer_invalidSequence);
    RUN_TEST(test_sig_filter_allpass_impulseResponse);
    RUN_TEST(test_sig_filter_halfbandFIR_interpolate_matchesConvolution);
    RUN_TEST(test_sig_filter_halfbandFIR_decimate_matchesConvolution);
    RUN_TEST(test_sig_filter_halfbandFIR_perSampleCalls);
    RUN_TEST(test_sig_filter_halfbandIIR_interpolate_matchesTransferFunction);
    RUN_TEST(test_sig_filter_halfbandIIR_decimate_matchesTransferFunction);
    RUN_TEST(test_sig_filter_halfbandIIR_perSampleCalls);
    RUN_TEST(test_sig_filter_OversamplingDesign_new_hasEmptyStages);
    RUN_TEST(test_sig_filter_Upsampler_new_rejectsInvalidArguments);
    RUN_TEST(test_sig_filter_Upsampler_new_reportsFailedAllocation);
    RUN_TEST(test_sig_filter_Downsampler_new_rejectsInvalidArguments);
    RUN_TEST(test_sig_filter_Downsampler_new_reportsFailedAllocation);
    RUN_TEST(test_sig_filter_Oversampler_new_rejectsInvalidArguments);
    RUN_TEST(test_sig_filter_Oversampler_new_reportsFailedAllocation);
    RUN_TEST(test_sig_filter_Upsampler_generate_matchesReference);
    RUN_TEST(test_sig_filter_Downsampler_generate_matchesReference);
    RUN_TEST(test_sig_filter_Upsampler_generate_callLengths);
    RUN_TEST(test_sig_filter_Downsampler_generate_callLengths);
    RUN_TEST(test_sig_filter_Upsampler_generate_doesNotAllocate);
    RUN_TEST(test_sig_filter_Downsampler_generate_doesNotAllocate);
    RUN_TEST(test_sig_filter_Upsampler_generate_exceedsCapacity);
    RUN_TEST(test_sig_filter_Downsampler_generate_exceedsCapacity);
    RUN_TEST(test_sig_filter_Oversampler_init_resetsState);
    RUN_TEST(test_sig_filter_Oversampler_iirSilenceReachesZero);
    RUN_TEST(test_dftBinMagnitude_knownSine);
    RUN_TEST(test_sig_filter_Oversampler_passbandRipple);
    RUN_TEST(test_sig_filter_Upsampler_imageRejection);
    RUN_TEST(test_sig_filter_Downsampler_aliasRejection);
    RUN_TEST(test_sig_filter_Oversampler_latency);
    RUN_TEST(test_sig_filter_Oversampler_aliasSweep);
    RUN_TEST(test_sig_dsp_SoftClip_matchesSoftClipFunction);
    RUN_TEST(test_sig_dsp_SoftClip_newOversampled_aliasSweep);
    RUN_TEST(test_sig_dsp_SoftClip_newOversampled_matchesOversampler);
    RUN_TEST(test_sig_SignalContext_newOversampled_scalesAudioSettings);
    RUN_TEST(test_sig_SignalContext_newOversampled_rejectsInvalidFactor);
    RUN_TEST(test_sig_SignalContext_newOversampled_reportsFailedAllocation);
    RUN_TEST(test_sig_dsp_SoftClip_newOversampled_reportsFailures);
    RUN_TEST(test_sig_dsp_Upsample_new_rejectsInvalidArguments);
    RUN_TEST(test_sig_dsp_Downsample_new_rejectsInvalidArguments);
    RUN_TEST(test_sig_dsp_oversampledRegion_matchesOversampledSoftClip);
    RUN_TEST(test_sig_dsp_boundarySignals_reportFailedAllocation);
    RUN_TEST(test_sig_dsp_oversampledRegion_unconnectedInputsAreSilent);
    RUN_TEST(test_sig_dsp_boundarySignals_allocateForBaseBlockSize);
    RUN_TEST(test_sig_dsp_NoiseGate_unconnectedThresholdIsSilent);
    RUN_TEST(test_sig_Signal_new_setsDefaults);
    RUN_TEST(test_sig_Signal_new_setsDefaultsOfEveryType);
    RUN_TEST(test_sig_Signal_destroy_freesSignalAndOutputs);
    RUN_TEST(test_sig_dsp_Oscillator_destroy_freesSignalAndOutputs);
    RUN_TEST(test_sig_Signal_new_reportsFailedAllocations);
    RUN_TEST(test_sig_dsp_vocabulary_describesType);
    RUN_TEST(test_sig_dsp_vocabulary_namesAreUnique);
    RUN_TEST(test_sig_dsp_vocabulary_createsAndDestroysEveryType);
    RUN_TEST(test_sig_dsp_vocabulary_everyTypeGeneratesFiniteDefaultOutput);
    RUN_TEST(test_sig_Signal_set);
    RUN_TEST(test_sig_Signal_set_rejectsInvalidArguments);
    RUN_TEST(test_sig_Signal_set_reportsMissingName);
    RUN_TEST(test_sig_Signal_connect);
    RUN_TEST(test_sig_Signal_connect_rejectsInvalidArguments);
    RUN_TEST(test_sig_Signal_connect_reportsMissingName);
    RUN_TEST(test_sig_dsp_Abs);
    RUN_TEST(test_sig_dsp_Abs_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_Abs_spec);
    RUN_TEST(test_sig_dsp_Clamp_new_clampsToUnitRange);
    RUN_TEST(test_sig_dsp_Clamp_changesRange);
    RUN_TEST(test_sig_dsp_Clamp_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_Clamp_spec);
    RUN_TEST(test_sig_dsp_ScaleOffset_new_passesSourceThrough);
    RUN_TEST(test_sig_dsp_ScaleOffset_changesParameters);
    RUN_TEST(test_sig_dsp_ScaleOffset_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_Add);
    RUN_TEST(test_sig_dsp_Sub);
    RUN_TEST(test_sig_dsp_Mul_multipliesEachSample);
    RUN_TEST(test_sig_dsp_Mul_unconnectedRightDoesNotScale);
    RUN_TEST(test_sig_dsp_Div);
    RUN_TEST(test_sig_dsp_Div_unconnectedRightDoesNotScale);
    RUN_TEST(test_sig_dsp_BinaryOp_unconnectedInputsAreSilent);
    RUN_TEST(test_sig_dsp_Invert);
    RUN_TEST(test_sig_dsp_Invert_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_Detent_new_snapsWithinOneHundredth);
    RUN_TEST(test_sig_dsp_Detent_changesTolerance);
    RUN_TEST(test_sig_dsp_Detent_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_LinearMap_new_passesBipolarRangeThrough);
    RUN_TEST(test_sig_dsp_LinearMap_clampsToSourceRange);
    RUN_TEST(test_sig_dsp_LinearMap_changesRanges);
    RUN_TEST(test_sig_dsp_LinearMap_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_LinearToFreq_new_isCenteredOnMiddleC);
    RUN_TEST(test_sig_dsp_LinearToFreq_changesMiddleFreq);
    RUN_TEST(test_sig_dsp_LinearToFreq_unconnectedSourceIsMiddleC);
    RUN_TEST(test_sig_dsp_Tanh);
    RUN_TEST(test_sig_dsp_Tanh_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_Branch);
    RUN_TEST(test_sig_dsp_Branch_unconnectedConditionIsSilent);
    RUN_TEST(test_sig_dsp_Branch_unconnectedOnAndOffAreSilent);
    RUN_TEST(test_sig_dsp_Sine);
    RUN_TEST(test_sig_dsp_Sine_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_LinearXFade);
    RUN_TEST(test_sig_dsp_LinearXFade_clampsMix);
    RUN_TEST(test_sig_dsp_LinearXFade_unconnectedMixIsCentered);
    RUN_TEST(test_sig_dsp_LinearXFade_unconnectedLeftAndRightAreSilent);
    RUN_TEST(test_sig_dsp_SineWavefolder);
    RUN_TEST(test_sig_dsp_SineWavefolder_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_SineWavefolder_new_foldsAtUnityGain);
    RUN_TEST(test_sig_dsp_SineWavefolder_unconnectedFactorDoesNotFold);
    RUN_TEST(test_sig_dsp_EMA_stepResponse);
    RUN_TEST(test_sig_dsp_EMA_changesAlpha);
    RUN_TEST(test_sig_dsp_EMA_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_Smooth_stepResponse);
    RUN_TEST(test_sig_dsp_Smooth_changesTime);
    RUN_TEST(test_sig_dsp_Smooth_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_ToggleGate);
    RUN_TEST(test_sig_dsp_ToggleGate_continuesAcrossBlocks);
    RUN_TEST(test_sig_dsp_ToggleGate_unconnectedTriggerIsSilent);
    RUN_TEST(test_sig_dsp_GatedTimer_firesOncePerGate);
    RUN_TEST(test_sig_dsp_GatedTimer_loops);
    RUN_TEST(test_sig_dsp_GatedTimer_resetsWhenGateCloses);
    RUN_TEST(test_sig_dsp_GatedTimer_continuesAcrossBlocks);
    RUN_TEST(test_sig_dsp_GatedTimer_firesForEachOneSampleGate);
    RUN_TEST(test_sig_dsp_GatedTimer_roundsDurationToNearestSample);
    RUN_TEST(test_sig_dsp_GatedTimer_unconnectedGateIsSilent);
    RUN_TEST(test_sig_dsp_GatedTimer_unconnectedDurationFiresOncePerGate);
    RUN_TEST(test_sig_dsp_TimedTriggerCounter_continuesAcrossBlocks);
    RUN_TEST(test_sig_dsp_TimedTriggerCounter_countsTriggerRisingFromNegative);
    RUN_TEST(test_sig_dsp_TimedTriggerCounter_roundsDurationToNearestSample);
    RUN_TEST(test_sig_dsp_TimedTriggerCounter_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_TimedTriggerCounter_unconnectedDurationAndCount);
    RUN_TEST(test_sig_dsp_Accumulate);
    RUN_TEST(test_sig_dsp_Accumulate_startsAtAccumulatorStart);
    RUN_TEST(test_sig_dsp_Accumulate_resets);
    RUN_TEST(test_sig_dsp_Accumulate_wraps);
    RUN_TEST(test_sig_dsp_Accumulate_new_wrapsBetweenZeroAndOne);
    RUN_TEST(test_sig_dsp_Accumulate_unconnectedInputsAreSilent);
    RUN_TEST(test_sig_dsp_DCBlock_stepResponse);
    RUN_TEST(test_sig_dsp_DCBlock_changesFrequency);
    RUN_TEST(test_sig_dsp_DCBlock_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_NoiseGate);
    RUN_TEST(test_sig_dsp_NoiseGate_comparesMagnitude);
    RUN_TEST(test_sig_dsp_NoiseGate_changesScaleAndOffset);
    RUN_TEST(test_sig_dsp_NoiseGate_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_SoftClip_new_compressesAboveDefaultThreshold);
    RUN_TEST(test_sig_dsp_SoftClip_changesThreshold);
    RUN_TEST(test_sig_dsp_SoftClip_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_ClockDetector_detectsFromSecondPulse);
    RUN_TEST(test_sig_dsp_ClockDetector_new_ignoresPulsesBelowThreshold);
    RUN_TEST(test_sig_dsp_ClockDetector_changesThreshold);
    RUN_TEST(test_sig_dsp_ClockDetector_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_ClockSource_outputsPulses);
    RUN_TEST(test_sig_dsp_ClockSource_outputsTappedTempo);
    RUN_TEST(test_sig_dsp_ClockSource_tappedPulsesStartOnBeat);
    RUN_TEST(test_sig_dsp_ClockSource_oneTapIsSilent);
    RUN_TEST(test_sig_dsp_ClockSource_averagesThirdTap);
    RUN_TEST(test_sig_dsp_ClockSource_thirdTapDoesNotRepeatPulse);
    RUN_TEST(test_sig_dsp_ClockSource_ignoresLateThirdTap);
    RUN_TEST(test_sig_dsp_ClockSource_pulseReplacesTappedTempo);
    RUN_TEST(test_sig_dsp_ClockSource_new_ignoresPulsesBelowThreshold);
    RUN_TEST(test_sig_dsp_ClockSource_changesThreshold);
    RUN_TEST(test_sig_dsp_ClockSource_unconnectedInputsAreSilent);
    RUN_TEST(test_sig_dsp_ClockPhasor_new_ignoresPulsesBelowThreshold);
    RUN_TEST(test_sig_dsp_ClockPhasor_changesThreshold);
    RUN_TEST(test_sig_dsp_ClockPhasor_unconnectedPulseIsSilent);
    RUN_TEST(test_sig_dsp_Calibrator_new_doesNotChangeSource);
    RUN_TEST(test_sig_dsp_Calibrator_calibratesSource);
    RUN_TEST(test_sig_dsp_Calibrator_replacesPreviousCalibration);
    RUN_TEST(test_sig_dsp_Calibrator_ignoresHighestAndLowestValues);
    RUN_TEST(test_sig_dsp_Calibrator_averagesShortRecordings);
    RUN_TEST(test_sig_dsp_Calibrator_extendsReadingsOutsideRecordedRange);
    RUN_TEST(test_sig_dsp_Calibrator_offsetsSourceOutsideEqualReadings);
    RUN_TEST(test_sig_dsp_Calibrator_unconnectedSourceIsSilent);
    RUN_TEST(test_sig_dsp_DelayTap_outputsSourceWithoutDelay);
    RUN_TEST(test_sig_dsp_DelayTap_doesNotWriteToDelayLine);
    RUN_TEST(test_sig_dsp_DelayTap_delaysWholeBlock);
    RUN_TEST(test_sig_dsp_DelayTap_limitsDelayToDelayLine);
    RUN_TEST(test_sig_dsp_DelayTap_repeatsNewestSampleForShortDelays);
    RUN_TEST(test_sig_dsp_Allpass_impulseResponse);
    RUN_TEST(test_sig_dsp_Allpass_impulseResponseWithNegativeGain);
    RUN_TEST(test_sig_dsp_Allpass_outputsSourceWithoutGain);
    RUN_TEST(test_sig_dsp_Comb_impulseResponse);
    RUN_TEST(test_sig_dsp_Comb_filtersOnlyFeedback);
    RUN_TEST(test_sig_dsp_Comb_filterKeepsLevelOfConstantSource);
    RUN_TEST(test_sig_dsp_Value_writesOutputAfterReset);
    RUN_TEST(test_sig_dsp_LFTriangle);
    RUN_TEST(test_sig_dsp_LFTriangle_continuesAcrossBlocks);
    RUN_TEST(test_sig_osc_Oscillator_accumulatePhase_reportsEndOfCycle);
    RUN_TEST(test_sig_osc_Oscillator_accumulatePhase_reportsPassingZero);
    RUN_TEST(test_sig_osc_Oscillator_accumulatePhase_isSilentWhenStopped);
    RUN_TEST(test_sig_dsp_SineOscillator_eoc);
    RUN_TEST(test_sig_dsp_SineOscillator_eoc_runningBackward);
    RUN_TEST(test_sig_dsp_SineOscillator_eoc_ignoresPhaseOffset);
    RUN_TEST(test_sig_dsp_SineOscillator_new_playsConcertA);
    RUN_TEST(test_sig_dsp_LFTriangle_eoc);
    RUN_TEST(test_sig_dsp_LFTriangle_new_completesOneCyclePerSecond);
    RUN_TEST(test_sig_dsp_WavetableOscillator_eoc);
    RUN_TEST(test_sig_dsp_WavetableBankOscillator_eoc);
    RUN_TEST(test_sig_dsp_AdditiveWavetableBankOscillator_eoc);
    RUN_TEST(test_sig_dsp_WavetableOscillator_new_playsConcertA);
    RUN_TEST(test_sig_dsp_WavetableBankOscillator_new_playsConcertA);
    RUN_TEST(test_sig_dsp_AdditiveWavetableBankOscillator_new_playsConcertA);
    RUN_TEST(test_sig_dsp_TwoOpFM_eoc);
    RUN_TEST(test_sig_dsp_TwoOpFM_new_playsBothOperatorsAtConcertA);
    RUN_TEST(test_sig_dsp_FastLFSineOscillator);
    RUN_TEST(test_sig_dsp_FastLFSineOscillator_new_completesOneCyclePerSecond);
    RUN_TEST(test_sig_dsp_Phasor_new_completesOneCyclePerSecond);
    RUN_TEST(test_sig_dsp_TiltEQ_passesSourceAtZeroGain);
    RUN_TEST(test_sig_dsp_TiltEQ_positiveGainBoostsHighs);
    RUN_TEST(test_sig_dsp_TiltEQ_negativeGainBoostsLows);
    RUN_TEST(test_sig_dsp_OnePoleLowPass);
    RUN_TEST(test_sig_dsp_OnePoleLowPass_isThreeDecibelsDownAtCutoff);
    RUN_TEST(test_sig_dsp_OnePoleHighPass_isThreeDecibelsDownAtCutoff);
    RUN_TEST(test_sig_dsp_OnePoleHighPass_blocksConstantSource);
    RUN_TEST(test_sig_dsp_OnePoleHighPass_passesHighestFrequency);
    RUN_TEST(test_sig_dsp_OnePoleLowPass_new_cutsOffAtOneKilohertz);
    RUN_TEST(test_sig_dsp_OnePoleHighPass_new_cutsOffAtOneKilohertz);
    RUN_TEST(test_sig_dsp_SVF_new_cutsOffAtOneKilohertz);
    RUN_TEST(test_sig_dsp_SVFLowPass_new_cutsOffAtOneKilohertz);
    RUN_TEST(test_sig_dsp_Ladder_new_cutsOffAtOneKilohertz);
    RUN_TEST(test_sig_dsp_TiltEQ_new_boostsBelowOneKilohertz);
    RUN_TEST(test_sig_dsp_Delay_spec);
    RUN_TEST(test_sig_dsp_DelayTap_spec);
    RUN_TEST(test_sig_dsp_DelayWrite_spec);
    RUN_TEST(test_sig_dsp_Comb_spec);
    RUN_TEST(test_sig_dsp_Allpass_spec);
    RUN_TEST(test_sig_dsp_OnePoleLowPass_spec);
    RUN_TEST(test_sig_dsp_OnePoleHighPass_spec);
    RUN_TEST(test_sig_dsp_Value_spec);
    RUN_TEST(test_sig_dsp_Phasor_spec);
    RUN_TEST(test_sig_dsp_RatioPhasor_spec);
    RUN_TEST(test_sig_dsp_SineOscillator_spec);
    RUN_TEST(test_sig_dsp_LFTriangle_spec);
    RUN_TEST(test_sig_dsp_FastLFSineOscillator_spec);
    RUN_TEST(test_sig_dsp_SVF_spec);
    RUN_TEST(test_sig_dsp_SVFLowPass_spec);
    RUN_TEST(test_sig_dsp_Ladder_spec);
    RUN_TEST(test_sig_dsp_TiltEQ_spec);
    RUN_TEST(test_sig_dsp_ScaleOffset_spec);
    RUN_TEST(test_sig_dsp_Add_spec);
    RUN_TEST(test_sig_dsp_Sub_spec);
    RUN_TEST(test_sig_dsp_Mul_spec);
    RUN_TEST(test_sig_dsp_Div_spec);
    RUN_TEST(test_sig_dsp_Invert_spec);
    RUN_TEST(test_sig_dsp_Detent_spec);
    RUN_TEST(test_sig_dsp_LinearMap_spec);
    RUN_TEST(test_sig_dsp_LinearToFreq_spec);
    RUN_TEST(test_sig_dsp_Tanh_spec);
    RUN_TEST(test_sig_dsp_Branch_spec);
    RUN_TEST(test_sig_dsp_Sine_spec);
    RUN_TEST(test_sig_dsp_LinearXFade_spec);
    RUN_TEST(test_sig_dsp_SineWavefolder_spec);
    RUN_TEST(test_sig_dsp_EMA_spec);
    RUN_TEST(test_sig_dsp_Smooth_spec);
    RUN_TEST(test_sig_dsp_ToggleGate_spec);
    RUN_TEST(test_sig_dsp_GatedTimer_spec);
    RUN_TEST(test_sig_dsp_TimedTriggerCounter_spec);
    RUN_TEST(test_sig_dsp_Accumulate_spec);
    RUN_TEST(test_sig_dsp_DCBlock_spec);
    RUN_TEST(test_sig_dsp_NoiseGate_spec);
    RUN_TEST(test_sig_dsp_SoftClip_spec);
    RUN_TEST(test_sig_dsp_ClockDetector_spec);
    RUN_TEST(test_sig_dsp_ClockSource_spec);
    RUN_TEST(test_sig_dsp_ClockPhasor_spec);
    RUN_TEST(test_sig_dsp_Calibrator_spec);
    RUN_TEST(test_sig_dsp_Dust_spec);
    RUN_TEST(test_sig_dsp_TimedGate_spec);
    RUN_TEST(test_sig_dsp_Sequencer_scalesHeldValueOnce);
    RUN_TEST(test_sig_dsp_Sequencer_playsShortStagesForOneSample);
    RUN_TEST(test_sig_dsp_List_wrapsToOnlyItem);
    RUN_TEST(test_sig_dsp_Chorus_addsDelayToSource);
    RUN_TEST(test_sig_dsp_Chorus_subtractsFeedback);
    RUN_TEST(test_sig_dsp_Chorus_modulatesDelayTime);
    RUN_TEST(test_sig_dsp_WavetableOscillator_spec);
    RUN_TEST(test_sig_dsp_WavetableBankOscillator_spec);
    RUN_TEST(test_sig_dsp_AdditiveWavetableBankOscillator_spec);
    RUN_TEST(test_sig_dsp_WavetableReader_spec);
    RUN_TEST(test_sig_dsp_WavetableBankReader_spec);
    RUN_TEST(test_sig_dsp_AdditiveWavetableBankReader_spec);
    RUN_TEST(test_sig_dsp_List_spec);
    RUN_TEST(test_sig_dsp_Sequencer_spec);
    RUN_TEST(test_sig_dsp_Chorus_sweepsThroughZeroWithoutClicks);
    RUN_TEST(test_sig_dsp_Chorus_sweepsThroughZeroWithFeedbackWithoutClicks);
    RUN_TEST(test_sig_dsp_Chorus_new_mixesSourceWithDelay);
    RUN_TEST(test_sig_dsp_Chorus_new_modulatesOncePerSecond);
    RUN_TEST(test_sig_dsp_Chorus_spec);
    RUN_TEST(test_sig_dsp_ConstantValue_spec);
    RUN_TEST(test_sig_dsp_DustGate_spec);
    RUN_TEST(test_sig_dsp_TwoOpFM_spec);
    RUN_TEST(test_sig_dsp_TwoOpFM_destroy_freesSineTable);
    RUN_TEST(test_sig_dsp_vocabulary_isSilentWithoutResources);
    RUN_TEST(test_sig_Signal_reset_keepsPorts);
    RUN_TEST(test_sig_dsp_TwoOpFM_reset_keepsSineTable);
    RUN_TEST(test_sig_dsp_Comb_reset_keepsDelayLine);
    RUN_TEST(test_sig_Signal_new_rejectsUnsupportedDefaultOfAudioInput);
    RUN_TEST(test_sig_Signal_setDefaults_restoresPorts);
    RUN_TEST(test_sig_Signal_silenceOutputs);
    RUN_TEST(test_sig_spec_findInput);
    RUN_TEST(test_sig_spec_findOutput);
    RUN_TEST(test_sig_spec_locatesPorts);
    RUN_TEST(test_sig_dsp_Comb_limitsDelayToDelayLine);
    RUN_TEST(test_sig_dsp_Allpass_limitsDelayToDelayLine);
    RUN_TEST(test_sig_dsp_SVF_band_peaksAtCutoff);
    RUN_TEST(test_sig_dsp_TwoOpFM_modulatorPhaseOffset);
    RUN_TEST(test_sig_dsp_TwoOpFM_feedbackOffsetsModulatorPhase);
    RUN_TEST(test_sig_dsp_DustGate_densityIsGatesPerSecond);
    RUN_TEST(test_sig_dsp_DustGate_bipolar);
    RUN_TEST(test_sig_dsp_vocabulary_outputDoesNotDependOnBlockSize);
    RUN_TEST(test_sig_dsp_vocabulary_resetsEveryType);
    RUN_TEST(test_sig_dsp_DustGate_reset_closesGate);
    RUN_TEST(test_sig_dsp_vocabulary_makesSoundWithResources);
    RUN_TEST(test_sig_Signal_init_initializesUninitializedMemory);
    RUN_TEST(test_sig_Signal_init_rejectsUnsupportedDefaultOfAudioInput);
    RUN_TEST(test_sig_Signal_reset_returnsToInitialState);
    RUN_TEST(test_sig_Signal_reset_ignoresSignalWithoutState);
    RUN_TEST(test_sig_Allocator_malloc_alignsForPointers);
    RUN_TEST(test_sig_Allocator_malloc_blocksDoNotOverlap);
    RUN_TEST(test_sig_Allocator_free_allowsReuse);
    RUN_TEST(test_sig_Allocator_free_mergesAdjacentBlocks);
    RUN_TEST(test_sig_Allocator_free_mergesBlocksFreedOutOfOrder);
    RUN_TEST(test_sig_Allocator_free_ignoresNULL);
    RUN_TEST(test_sig_Allocator_malloc_exhausted);
    RUN_TEST(test_sig_Allocator_malloc_largerThanHeap);
    RUN_TEST(test_sig_Allocator_init_freesWholeHeap);
    RUN_TEST(test_sig_Allocator_init_heapTooSmall);
    RUN_TEST(test_sig_TLSFAllocator_init_noRoomForBlocks);
    RUN_TEST(test_sig_TLSFAllocator_init_misalignedHeap);
    RUN_TEST(test_constructors_reportSuccess);
    RUN_TEST(test_constructors_reportFailedAllocations);
    RUN_TEST(test_constructors_acceptEmptyObjects);
    RUN_TEST(test_sig_BufferView_new_rejectsInvalidRange);
    RUN_TEST(test_sig_Status_reportResult_keepsFirstError);
    RUN_TEST(test_sig_Signal_prepare_usesContextAllocator);
    RUN_TEST(test_sig_Signal_prepare_describesMemoryRequest);
    RUN_TEST(test_sig_Signal_prepare_usesChosenAllocator);
    RUN_TEST(test_sig_Signal_prepare_freesWithPreviousAllocator);
    RUN_TEST(test_sig_Signal_prepare_reportsRefusedRequest);
    RUN_TEST(test_sig_Signal_prepare_replacesDelayLine);
    RUN_TEST(test_sig_Signal_prepare_reportsFailedAllocations);
    RUN_TEST(test_sig_Signal_prepare_rejectsInvalidMaxDelayTime);
    RUN_TEST(test_sig_prepareSignals_preparesEverySignal);
    RUN_TEST(test_sig_prepareSignals_reportsMissingSignal);
    RUN_TEST(test_sig_SignalContext_newOversampled_sharesMemoryPlacement);

    return UNITY_END();
}
