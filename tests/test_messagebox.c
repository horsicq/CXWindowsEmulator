#include <xxemul/xxemul_devices.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

enum { YES = 6, NO = 7, CANCEL = 2, CLOSE = 0xf060, MAX_OBJECTS = 32 };

typedef struct dialog {
    xxemul_windows_gui_object objects[MAX_OBJECTS];
    size_t count;
    const xxemul_windows_gui_object *window, *label, *yes, *no, *cancel, *close;
} dialog;

static int valid_uuid(const char *text)
{
    if (strlen(text) != 36u) return 0;
    for (size_t i = 0; i < 36u; ++i) {
        int separator = i == 8u || i == 13u || i == 18u || i == 23u;
        if (separator ? text[i] != '-' : !isxdigit((unsigned char)text[i])) return 0;
    }
    return 1;
}

static void run_until(xxemul *guest, xxemul_status expected)
{
    xxemul_status status = xxemul_run(guest, 50000, NULL);
    if (status != expected) {
        uint64_t address = 0;
        const char *error = xxemul_process_error(guest);
        xxemul_get_current_address(guest, &address);
        fprintf(stderr, "Expected %s, got %s at 0x%llx. %s\n", xxemul_status_string(expected),
                xxemul_status_string(status), (unsigned long long)address, error ? error : "");
        exit(1);
    }
}

static xxemul *start(const char *path)
{
    xxemul_status status;
    xxemul *guest = xxemul_create_image_file(XXEMUL_IMAGE_PE64, path, &status);
    CHECK(guest != NULL && status == XXEMUL_STATUS_OK);
    const char *arguments[] = {path};
    CHECK(xxemul_start_process(guest, XXEMUL_IMAGE_PE64, path, ".", 1, arguments) == XXEMUL_STATUS_OK);
    CHECK(xxemul_windows_enable_display(guest) == XXEMUL_STATUS_OK);
    run_until(guest, XXEMUL_STATUS_INPUT_REQUIRED);
    return guest;
}

static void read_dialog(xxemul *guest, dialog *out)
{
    *out = (dialog){0};
    size_t expected = 0;
    CHECK(xxemul_windows_gui_snapshot(guest, NULL, 0, &expected) == XXEMUL_STATUS_OK);
    CHECK(expected >= 6u && expected <= MAX_OBJECTS);
    CHECK(xxemul_windows_gui_snapshot(guest, out->objects, MAX_OBJECTS, &out->count) == XXEMUL_STATUS_OK);
    CHECK(expected == out->count);
    for (size_t i = 0; i < out->count; ++i) {
        const xxemul_windows_gui_object *object = &out->objects[i];
        CHECK(valid_uuid(object->uuid));
        CHECK(object->width > 0 && object->height > 0);
        for (size_t j = 0; j < i; ++j) CHECK(strcmp(object->uuid, out->objects[j].uuid) != 0);
        if (object->role == XXEMUL_WINDOWS_GUI_ROLE_DIALOG) out->window = object;
        if (object->role == XXEMUL_WINDOWS_GUI_ROLE_LABEL && strstr(object->title, "Choose Yes")) out->label = object;
        if (object->role == XXEMUL_WINDOWS_GUI_ROLE_BUTTON) {
            if (object->control_id == YES) out->yes = object;
            if (object->control_id == NO) out->no = object;
            if (object->control_id == CANCEL) out->cancel = object;
            if (object->control_id == CLOSE) out->close = object;
        }
    }
    CHECK(out->window && out->label && out->yes && out->no && out->cancel && out->close);
    CHECK(strcmp(out->window->title, "CX MessageBox test") == 0 && !out->window->parent_uuid[0]);
    const xxemul_windows_gui_object *children[] = { out->label, out->yes, out->no, out->cancel, out->close };
    for (size_t i = 0; i < sizeof(children) / sizeof(*children); ++i) {
        const xxemul_windows_gui_object *child = children[i];
        CHECK(strcmp(child->parent_uuid, out->window->uuid) == 0);
        CHECK(child->flags & XXEMUL_WINDOWS_GUI_VISIBLE);
        CHECK(child->x >= out->window->x && child->y >= out->window->y);
        CHECK(child->x + child->width <= out->window->x + out->window->width);
        CHECK(child->y + child->height <= out->window->y + out->window->height);
    }
}

static void check_frame(xxemul *guest, const dialog *current, const char *image)
{
    xxemul_devices *devices = xxemul_devices_create();
    xxemul_video_frame frame;
    CHECK(devices != NULL);
    CHECK(xxemul_windows_publish_video(guest, devices) == XXEMUL_STATUS_OK);
    CHECK(xxemul_devices_get_frame(devices, &frame));
    CHECK(frame.format == XXEMUL_VIDEO_ARGB32 && frame.width == 640 && frame.height == 480);
    CHECK(current->window->x >= 0 && current->window->y >= 0);
    CHECK(current->window->x + current->window->width <= (int32_t)frame.width);
    CHECK(current->window->y + current->window->height <= (int32_t)frame.height);
    const uint32_t *pixels = frame.pixels;
    size_t stride = frame.stride / sizeof(*pixels);
    size_t nonbackground = 0;
    for (unsigned y = 0; y < frame.height; ++y) {
        for (unsigned x = 0; x < frame.width; ++x) {
            if (pixels[y * stride + x] != pixels[0]) ++nonbackground;
        }
    }
    CHECK(nonbackground >= 1000);

    if (image) {
        FILE *file = fopen(image, "wb");
        CHECK(file != NULL);
        CHECK(fprintf(file, "P6\n%u %u\n255\n", frame.width, frame.height) > 0);
        for (unsigned y = 0; y < frame.height; ++y) {
            for (unsigned x = 0; x < frame.width; ++x) {
                uint32_t value = pixels[y * stride + x];
                unsigned char rgb[] = {(unsigned char)(value >> 16), (unsigned char)(value >> 8), (unsigned char)value};
                CHECK(fwrite(rgb, 1, sizeof(rgb), file) == sizeof(rgb));
            }
        }
        CHECK(fclose(file) == 0);
    }
    xxemul_devices_destroy(devices);
}

static void send(xxemul *guest, xxemul_input_event event)
{
    CHECK(xxemul_windows_device_input(guest, &event) == XXEMUL_STATUS_OK);
}

static void tap_key(xxemul *guest, const char *uuid, uint16_t key)
{
    xxemul_input_event event = {.type = XXEMUL_INPUT_KEY, .key = key, .pressed = 1};
    CHECK(xxemul_windows_gui_input(guest, uuid, &event) == XXEMUL_STATUS_OK);
    event.pressed = 0;
    CHECK(xxemul_windows_gui_input(guest, uuid, &event) == XXEMUL_STATUS_OK);
}

static void done(xxemul *guest, int result, const char *closed_id)
{
    run_until(guest, XXEMUL_STATUS_HALTED);
    CHECK(xxemul_process_exit_code(guest) == result);
    size_t count = 0;
    CHECK(xxemul_windows_gui_snapshot(guest, NULL, 0, &count) == XXEMUL_STATUS_OK && count == 0);
    CHECK(xxemul_windows_gui_activate(guest, closed_id) == XXEMUL_STATUS_INVALID_ARGUMENT);
    xxemul_destroy(guest);
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 2;
    dialog info, repeated;
    xxemul *guest = start(argv[1]);
    read_dialog(guest, &info);
    check_frame(guest, &info, argc == 4 ? argv[3] : NULL);
    read_dialog(guest, &repeated);
    CHECK(strcmp(info.yes->uuid, repeated.yes->uuid) == 0);

    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE,
                                    .x = info.yes->x + info.yes->width / 2,
                                    .y = info.yes->y + info.yes->height / 2});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    done(guest, YES, info.yes->uuid);

    guest = start(argv[1]);
    read_dialog(guest, &info);
    CHECK(strcmp(info.yes->uuid, repeated.yes->uuid) != 0);
    CHECK(info.no->flags & XXEMUL_WINDOWS_GUI_FOCUSED);
    tap_key(guest, NULL, 0x28);  /* Enter selects the default No button. */
    done(guest, NO, info.no->uuid);

    guest = start(argv[1]);
    read_dialog(guest, &info);
    tap_key(guest, NULL, 0x2b);  /* Tab moves from No to Cancel. */
    read_dialog(guest, &repeated);
    CHECK((repeated.cancel->flags & XXEMUL_WINDOWS_GUI_FOCUSED) != 0);
    tap_key(guest, NULL, 0x28);
    done(guest, CANCEL, info.cancel->uuid);

    guest = start(argv[2]);
    read_dialog(guest, &info);
    CHECK(xxemul_windows_gui_activate(guest, info.no->uuid) == XXEMUL_STATUS_OK);
    done(guest, NO, info.no->uuid);

    guest = start(argv[2]);
    read_dialog(guest, &info);
    tap_key(guest, info.yes->uuid, 0x28);  /* Explicit control targeting. */
    done(guest, YES, info.yes->uuid);

    guest = start(argv[2]);
    read_dialog(guest, &info);
    tap_key(guest, NULL, 0x29);  /* Escape selects Cancel. */
    done(guest, CANCEL, info.cancel->uuid);

    guest = start(argv[2]);
    read_dialog(guest, &info);
    CHECK(xxemul_windows_gui_activate(guest, info.close->uuid) == XXEMUL_STATUS_OK);
    done(guest, CANCEL, info.close->uuid);

    guest = start(argv[1]);
    read_dialog(guest, &info);
    xxemul_input_event motion = {.type = XXEMUL_INPUT_POINTER_ABSOLUTE,
                                 .x = info.yes->x + info.yes->width / 2,
                                 .y = info.yes->y + info.yes->height / 2};
    CHECK(xxemul_windows_gui_input(guest, info.yes->uuid, &motion) == XXEMUL_STATUS_OK);
    xxemul_input_event button = {.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1};
    CHECK(xxemul_windows_gui_input(guest, info.yes->uuid, &button) == XXEMUL_STATUS_OK);
    button.pressed = 0;
    CHECK(xxemul_windows_gui_input(guest, info.yes->uuid, &button) == XXEMUL_STATUS_OK);
    done(guest, YES, info.yes->uuid);
    return 0;
}
