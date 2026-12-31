#include <float.h>
#include <unity.h>
#include <libsignaletic-json.h>

#define TEXT_CAPACITY 2048
#define HEAP_SIZE 16384

char text[TEXT_CAPACITY];
struct sig_json_BufferWriter buffer;
struct sig_json_Writer* writer = &buffer.writer;
struct sig_Status status;

void setUp(void) {
    sig_json_BufferWriter_init(&buffer, text, TEXT_CAPACITY);
    sig_Status_init(&status);
}

void tearDown(void) {}

void assertSuccessAndText(const char* expected) {
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EQUAL_STRING(expected, text);
}

void test_sig_json_writeText(void) {
    sig_json_writeText(writer, "one ", &status);
    sig_json_writeText(writer, "two", &status);

    assertSuccessAndText("one two");
}

void test_sig_json_writeText_exceedsCapacity(void) {
    char small[6] = "";
    sig_json_BufferWriter_init(&buffer, small, 5);
    small[5] = '!';

    sig_json_writeText(writer, "four", &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    sig_json_writeText(writer, "5", &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_EXCEEDS_CAPACITY, status.result);
    TEST_ASSERT_EQUAL_STRING("four", small);
    TEST_ASSERT_EQUAL_CHAR('!', small[5]);
}

void test_sig_json_writeText_stopsAfterError(void) {
    char small[5];
    sig_json_BufferWriter_init(&buffer, small, 5);

    sig_json_writeText(writer, "too long", &status);
    sig_Status_init(&status);
    sig_json_writeText(writer, "ok", &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_EXCEEDS_CAPACITY, status.result);
    TEST_ASSERT_EQUAL_STRING("", small);
}

void test_sig_json_writeString(void) {
    sig_json_writeString(writer, "sig.dsp.mul", &status);

    assertSuccessAndText("\"sig.dsp.mul\"");
}

void test_sig_json_writeString_escapes(void) {
    sig_json_writeString(writer, "a \"b\" \\ \n \x1f \xc3\xa9", &status);

    assertSuccessAndText(
        "\"a \\\"b\\\" \\\\ \\u000a \\u001f \xc3\xa9\"");
}

void test_sig_json_writeFloat(void) {
    const float values[] = {0.0f, 0.1f, 261.6256f, -1000.0f, FLT_MAX};
    const char* expected[] = {"0", "0.1", "261.6256", "-1000",
        "3.4028235e+38"};

    for (size_t i = 0; i < 5; i++) {
        sig_json_BufferWriter_init(&buffer, text, TEXT_CAPACITY);
        sig_json_writeFloat(writer, values[i], &status);
        assertSuccessAndText(expected[i]);
    }
}

void test_sig_json_writeFloat_notFinite(void) {
    const float values[] = {NAN, INFINITY, -INFINITY};

    for (size_t i = 0; i < 3; i++) {
        sig_json_BufferWriter_init(&buffer, text, TEXT_CAPACITY);
        sig_json_writeFloat(writer, values[i], &status);

        TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
        TEST_ASSERT_EQUAL_STRING("", text);
    }
}

void test_sig_json_writesNestedObjectsAndArrays(void) {
    sig_json_beginObject(writer, &status);
    sig_json_beginMember(writer, "gains", &status);
    sig_json_beginArray(writer, &status);
    sig_json_beginItem(writer, &status);
    sig_json_writeFloat(writer, 0.5f, &status);
    sig_json_beginItem(writer, &status);
    sig_json_writeFloat(writer, 1.0f, &status);
    sig_json_endArray(writer, &status);
    sig_json_beginMember(writer, "view", &status);
    sig_json_beginObject(writer, &status);
    sig_json_endObject(writer, &status);
    sig_json_beginMember(writer, "name", &status);
    sig_json_writeString(writer, "mixer", &status);
    sig_json_endObject(writer, &status);

    assertSuccessAndText(
        "{\n"
        "    \"gains\": [\n"
        "        0.5,\n"
        "        1\n"
        "    ],\n"
        "    \"view\": {},\n"
        "    \"name\": \"mixer\"\n"
        "}");
}

void test_sig_json_endObject_withoutBegin(void) {
    sig_json_endObject(writer, &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    TEST_ASSERT_EQUAL_STRING("", text);
}

const struct sig_spec_Port gainInputs[] = {
    {"source", 0, SIG_SPEC_PORT_RATE_AUDIO, 0.0f},
    {"gain", 0, SIG_SPEC_PORT_RATE_CONTROL, 1.0f}
};

const struct sig_spec_Port gainOutputs[] = {
    {"main", 0, SIG_SPEC_PORT_RATE_AUDIO, 0.0f},
    {"level", 0, SIG_SPEC_PORT_RATE_CONTROL, 0.0f}
};

const struct sig_spec_Signal gainSpec = {
    .name = "test.gain",
    .inputs = gainInputs,
    .numInputs = 2,
    .outputs = gainOutputs,
    .numOutputs = 2
};

void test_sig_json_writeInput(void) {
    sig_json_writeInput(writer, &gainInputs[1], &status);

    assertSuccessAndText("{ \"name\": \"gain\", \"rate\": \"control\", "
        "\"default\": 1 }");
}

void test_sig_json_writeOutput(void) {
    sig_json_writeOutput(writer, &gainOutputs[0], &status);

    assertSuccessAndText("{ \"name\": \"main\", \"rate\": \"audio\" }");
}

void test_sig_json_writeSignal(void) {
    sig_json_writeSignal(writer, &gainSpec, &status);

    assertSuccessAndText(
        "{\n"
        "    \"name\": \"test.gain\",\n"
        "    \"inputs\": [\n"
        "        { \"name\": \"source\", \"rate\": \"audio\", "
        "\"default\": 0 },\n"
        "        { \"name\": \"gain\", \"rate\": \"control\", "
        "\"default\": 1 }\n"
        "    ],\n"
        "    \"outputs\": [\n"
        "        { \"name\": \"main\", \"rate\": \"audio\" },\n"
        "        { \"name\": \"level\", \"rate\": \"control\" }\n"
        "    ]\n"
        "}");
}

void test_sig_json_writeVocabulary(void) {
    const struct sig_spec_Signal silence = {.name = "test.silence"};
    const struct sig_spec_VocabularyEntry entries[] = {
        {"test_Gain_spec", &gainSpec},
        {"test_Silence_spec", &silence}
    };
    const struct sig_spec_Vocabulary vocabulary = {
        .entries = entries,
        .numEntries = 2
    };

    sig_json_writeVocabulary(writer, &vocabulary, &status);

    assertSuccessAndText(
        "{\n"
        "    \"types\": {\n"
        "        \"test.gain\": {\n"
        "            \"spec\": \"test_Gain_spec\",\n"
        "            \"inputs\": [\n"
        "                { \"name\": \"source\", \"rate\": \"audio\", "
        "\"default\": 0 },\n"
        "                { \"name\": \"gain\", \"rate\": \"control\", "
        "\"default\": 1 }\n"
        "            ],\n"
        "            \"outputs\": [\n"
        "                { \"name\": \"main\", \"rate\": \"audio\" },\n"
        "                { \"name\": \"level\", \"rate\": \"control\" }\n"
        "            ]\n"
        "        },\n"
        "        \"test.silence\": {\n"
        "            \"spec\": \"test_Silence_spec\",\n"
        "            \"inputs\": [],\n"
        "            \"outputs\": []\n"
        "        }\n"
        "    }\n"
        "}");
}

char heapMemory[HEAP_SIZE];
struct sig_AllocatorHeap heap = {.length = HEAP_SIZE, .memory = heapMemory};
struct sig_Allocator allocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &heap
};

void test_sig_json_BufferWriter_new(void) {
    allocator.impl->init(&allocator);

    // Without freeing, the heap has room for only one of these.
    for (size_t i = 0; i < 2; i++) {
        struct sig_json_BufferWriter* self = sig_json_BufferWriter_new(
            &allocator, HEAP_SIZE / 2, &status);
        TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
        TEST_ASSERT_EQUAL_STRING("", self->text);

        sig_json_writeText(&self->writer, "new", &status);

        TEST_ASSERT_EQUAL_STRING("new", self->text);
        sig_json_BufferWriter_destroy(&allocator, self);
    }
}

void test_sig_json_BufferWriter_new_zeroCapacity(void) {
    allocator.impl->init(&allocator);

    struct sig_json_BufferWriter* self = sig_json_BufferWriter_new(&allocator,
        0, &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_INVALID_ARGUMENT, status.result);
    TEST_ASSERT_NULL(self);
}

void test_sig_json_BufferWriter_new_outOfMemory(void) {
    allocator.impl->init(&allocator);

    // The writer fits in the heap, but its text does not.
    struct sig_json_BufferWriter* self = sig_json_BufferWriter_new(&allocator,
        2 * HEAP_SIZE, &status);

    TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
    TEST_ASSERT_NULL(self);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_sig_json_writeText);
    RUN_TEST(test_sig_json_writeText_exceedsCapacity);
    RUN_TEST(test_sig_json_writeText_stopsAfterError);
    RUN_TEST(test_sig_json_writeString);
    RUN_TEST(test_sig_json_writeString_escapes);
    RUN_TEST(test_sig_json_writeFloat);
    RUN_TEST(test_sig_json_writeFloat_notFinite);
    RUN_TEST(test_sig_json_writesNestedObjectsAndArrays);
    RUN_TEST(test_sig_json_endObject_withoutBegin);
    RUN_TEST(test_sig_json_writeInput);
    RUN_TEST(test_sig_json_writeOutput);
    RUN_TEST(test_sig_json_writeSignal);
    RUN_TEST(test_sig_json_writeVocabulary);
    RUN_TEST(test_sig_json_BufferWriter_new);
    RUN_TEST(test_sig_json_BufferWriter_new_zeroCapacity);
    RUN_TEST(test_sig_json_BufferWriter_new_outOfMemory);

    return UNITY_END();
}
