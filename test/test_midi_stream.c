/* Host-driven MIDI stream and parser regression tests. */
#include "test.h"
#include "fluidsynth.h"
#include "fluid_midi.h"

static void send_byte(fluid_midi_stream_t *stream, unsigned char byte)
{
    TEST_ASSERT(fluid_midi_stream_write(stream, byte) == FLUID_OK);
}

static void check_cc(fluid_synth_t *synth, int control, int expected)
{
    int value = -1;

    TEST_SUCCESS(fluid_synth_get_cc(synth, 0, control, &value));
    TEST_ASSERT(value == expected);
}

static void test_parser(void)
{
    fluid_midi_parser_t *parser = new_fluid_midi_parser();
    fluid_midi_event_t *event;

    TEST_ASSERT(parser != NULL);
    TEST_ASSERT(fluid_midi_parser_parse(parser, 0x90) == NULL);
    TEST_ASSERT(fluid_midi_parser_parse(parser, 60) == NULL);
    event = fluid_midi_parser_parse(parser, 0xf8);
    TEST_ASSERT(event != NULL && event->type == MIDI_SYNC);
    event = fluid_midi_parser_parse(parser, 100);
    TEST_ASSERT(event != NULL && event->type == NOTE_ON);
    TEST_ASSERT(event->param1 == 60 && event->param2 == 100);
    TEST_ASSERT(fluid_midi_parser_parse(parser, 61) == NULL);
    event = fluid_midi_parser_parse(parser, 0xfe);
    TEST_ASSERT(event != NULL && event->type == MIDI_ACTIVE_SENSING);
    event = fluid_midi_parser_parse(parser, 0);
    TEST_ASSERT(event != NULL && event->type == NOTE_ON);
    TEST_ASSERT(event->param1 == 61 && event->param2 == 0);

    TEST_ASSERT(fluid_midi_parser_parse(parser, 0xf0) == NULL);
    TEST_ASSERT(fluid_midi_parser_parse(parser, 0x7e) == NULL);
    event = fluid_midi_parser_parse(parser, 0xf8);
    TEST_ASSERT(event != NULL && event->type == MIDI_SYNC);
    TEST_ASSERT(fluid_midi_parser_parse(parser, 0x7f) == NULL);
    event = fluid_midi_parser_parse(parser, 0xf7);
    TEST_ASSERT(event != NULL && event->type == MIDI_SYSEX);
    TEST_ASSERT(event->param1 == 2);
    TEST_ASSERT(((unsigned char *)event->paramptr)[0] == 0x7e);
    TEST_ASSERT(((unsigned char *)event->paramptr)[1] == 0x7f);

    TEST_ASSERT(fluid_midi_parser_parse(parser, 0xf0) == NULL);
    for(unsigned int i = 0; i <= FLUID_MIDI_PARSER_MAX_DATA_SIZE; ++i)
    {
        TEST_ASSERT(fluid_midi_parser_parse(parser, 1) == NULL);
    }
    TEST_ASSERT(fluid_midi_parser_parse(parser, 0xf7) == NULL);
    TEST_ASSERT(fluid_midi_parser_parse(parser, 0xc0) == NULL);
    event = fluid_midi_parser_parse(parser, 3);
    TEST_ASSERT(event != NULL && event->type == PROGRAM_CHANGE);
    TEST_ASSERT(event->param1 == 3 && event->param2 == 0);
    delete_fluid_midi_parser(parser);
}

int main(void)
{
    fluid_settings_t *settings = new_fluid_settings();
    fluid_synth_t *synth;
    fluid_midi_stream_t *stream;

    test_parser();
    TEST_ASSERT(settings != NULL);
    synth = new_fluid_synth(settings);
    TEST_ASSERT(synth != NULL);
    stream = new_fluid_midi_stream(synth);
    TEST_ASSERT(stream != NULL);

    send_byte(stream, 0xb0);
    send_byte(stream, 7);
    send_byte(stream, 0xf8);
    send_byte(stream, 55);
    check_cc(synth, 7, 55);
    send_byte(stream, 7);
    send_byte(stream, 0xfe);
    send_byte(stream, 66);
    check_cc(synth, 7, 66);

    send_byte(stream, 7);
    fluid_midi_stream_reset(stream);
    send_byte(stream, 99);
    check_cc(synth, 7, 66);

    send_byte(stream, 0xb0);
    send_byte(stream, 7);
    send_byte(stream, 44);
    check_cc(synth, 7, 44);
    send_byte(stream, 0xff);
    send_byte(stream, 7);
    send_byte(stream, 23);
    {
        int value;
        TEST_SUCCESS(fluid_synth_get_cc(synth, 0, 7, &value));
        TEST_ASSERT(value != 23);
    }

    delete_fluid_midi_stream(stream);
    delete_fluid_synth(synth);
    delete_fluid_settings(settings);
    return 0;
}
