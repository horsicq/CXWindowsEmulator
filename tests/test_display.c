#include <xxemul/xxemul_devices.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expect(int condition, const char *description, xxemul_status status)
{
    if (!condition) {
        fprintf(stderr, "%s (%s)\n", description, xxemul_status_string(status));
        exit(1);
    }
}

static void run_until(xxemul *guest, xxemul_status expected)
{
    uint64_t executed;
    xxemul_status status = xxemul_run(guest, 50000, &executed);
    if (status != expected) {
        uint64_t address = 0;
        const char *detail = xxemul_process_error(guest);
        xxemul_get_current_address(guest, &address);
        fprintf(stderr, "Guest address 0x%llx. %s\n", (unsigned long long)address, detail ? detail : "");
    }
    expect(status == expected, "Unexpected guest status", status);
}

static void send(xxemul *guest, xxemul_input_event event)
{
    xxemul_status status = xxemul_windows_device_input(guest, &event);
    expect(status == XXEMUL_STATUS_OK, "Cannot send guest input", status);
}

static void check_frame(xxemul *guest, xxemul_devices *devices, int click, int key)
{
    xxemul_video_frame frame;
    xxemul_status status = xxemul_windows_publish_video(guest, devices);
    expect(status == XXEMUL_STATUS_OK, "Cannot publish GDI frame", status);
    expect(xxemul_devices_get_frame(devices, &frame), "Missing GDI frame", status);
    expect(frame.width == 128 && frame.height == 96 && frame.format == XXEMUL_VIDEO_ARGB32, "Wrong GDI frame geometry", status);
    const uint32_t *pixels = frame.pixels;
    size_t stride = frame.stride / sizeof(*pixels);
    expect(pixels[3] == 0xffffffffu, "Initial GDI drawing was lost", status);
    expect(pixels[30 * stride + 25] == (click ? 0xffffffffu : 0xff000000u), "Mouse input did not reach guest GDI", status);
    expect(pixels[51 * stride + 41] == (key ? 0xffffffffu : 0xff000000u), "Physical key-down did not reach the guest", status);
    expect(pixels[51 * stride + 73] == (key ? 0xffffffffu : 0xff000000u), "Reset did not release the guest key", status);
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    xxemul_status status;
    xxemul *guest = xxemul_create_image_file(XXEMUL_IMAGE_PE64, argv[1], &status);
    expect(guest != NULL, "Cannot load GUI guest", status);
    const char *arguments[] = {argv[1]};
    status = xxemul_start_process(guest, XXEMUL_IMAGE_PE64, argv[1], ".", 1, arguments);
    expect(status == XXEMUL_STATUS_OK, "Cannot start GUI guest", status);
    expect(xxemul_windows_enable_display(guest) == XXEMUL_STATUS_OK, "Cannot enable display", status);
    xxemul_devices *devices = xxemul_devices_create();
    expect(devices != NULL, "Cannot allocate device session", XXEMUL_STATUS_OUT_OF_MEMORY);

    run_until(guest, XXEMUL_STATUS_INPUT_REQUIRED);
    check_frame(guest, devices, 0, 0);
    xxemul_windows_gui_object objects[8];
    size_t count = 0;
    status = xxemul_windows_gui_snapshot(guest, objects, 8, &count);
    expect(status == XXEMUL_STATUS_OK && count == 1, "Missing ordinary window snapshot", status);
    const xxemul_windows_gui_object *window = &objects[0];
    expect(window->role == XXEMUL_WINDOWS_GUI_ROLE_WINDOW && strlen(window->uuid) == 36 &&
           strcmp(window->title, "CX guest display test") == 0 && !window->parent_uuid[0] &&
           window->x == 0 && window->y == 0 && window->width == 128 && window->height == 96,
           "Wrong ordinary window identity or geometry", status);
    xxemul_input_event motion = {.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = 24, .y = 29};
    status = xxemul_windows_gui_input(guest, window->uuid, &motion);
    expect(status == XXEMUL_STATUS_OK, "Cannot send input to ordinary window UUID", status);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = 0x14, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_RESET});
    run_until(guest, XXEMUL_STATUS_INPUT_REQUIRED);
    check_frame(guest, devices, 1, 1);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_TEXT, .codepoint = 'q'});
    run_until(guest, XXEMUL_STATUS_HALTED);
    expect(xxemul_process_exit_code(guest) == 0, "Wrong guest exit status", XXEMUL_STATUS_HALTED);
    xxemul_devices_destroy(devices);
    xxemul_destroy(guest);
    return 0;
}
