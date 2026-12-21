#include <xxemul/xxemul_devices.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { fprintf(stderr, "line %d: %s\n", __LINE__, #condition); exit(1); } \
} while (0)

enum { CAPACITY = 32 };

typedef struct snapshot {
    xxemul_windows_gui_object objects[CAPACITY];
    size_t count;
} snapshot;

static xxemul *open_guest(const char *path)
{
    xxemul_status status;
    xxemul *guest = xxemul_create_image_file(XXEMUL_IMAGE_PE64, path, &status);
    CHECK(guest && status == XXEMUL_STATUS_OK);
    const char *args[] = {path};
    CHECK(xxemul_start_process(guest, XXEMUL_IMAGE_PE64, path, ".", 1, args) == XXEMUL_STATUS_OK);
    CHECK(xxemul_windows_enable_display(guest) == XXEMUL_STATUS_OK);
    return guest;
}

static void run_until(xxemul *guest, xxemul_status expected)
{
    xxemul_status status = xxemul_run(guest, 50000, NULL);
    if (status != expected) {
        uint64_t address = 0;
        const char *error = xxemul_process_error(guest);
        xxemul_get_current_address(guest, &address);
        fprintf(stderr, "Expected %s, got %s at 0x%llx (guest exit %d). %s\n",
                xxemul_status_string(expected), xxemul_status_string(status), (unsigned long long)address,
                xxemul_process_exit_code(guest), error ? error : "");
        exit(1);
    }
}

static void read_snapshot(xxemul *guest, snapshot *out)
{
    CHECK(xxemul_windows_gui_snapshot(guest, out->objects, CAPACITY, &out->count) == XXEMUL_STATUS_OK);
}

static const xxemul_windows_gui_object *by_title(const snapshot *out, const char *title)
{
    for (size_t i = 0; i < out->count; ++i) if (strcmp(out->objects[i].title, title) == 0) return &out->objects[i];
    return NULL;
}

static const xxemul_windows_gui_object *by_id(const snapshot *out, unsigned id)
{
    for (size_t i = 0; i < out->count; ++i) if (out->objects[i].control_id == id) return &out->objects[i];
    return NULL;
}

static void check_child(const xxemul_windows_gui_object *parent, const xxemul_windows_gui_object *child)
{
    CHECK(parent && child);
    CHECK(strlen(parent->uuid) == 36u && strlen(child->uuid) == 36u);
    CHECK(strcmp(child->parent_uuid, parent->uuid) == 0 && strcmp(child->uuid, parent->uuid) != 0);
    CHECK(child->width > 0 && child->height > 0 && (child->flags & XXEMUL_WINDOWS_GUI_VISIBLE));
    CHECK(child->x >= parent->x && child->y >= parent->y);
    CHECK(child->x + child->width <= parent->x + parent->width);
    CHECK(child->y + child->height <= parent->y + parent->height);
}

static void check_frame(xxemul *guest, const char *path)
{
    xxemul_devices *devices = xxemul_devices_create();
    xxemul_video_frame frame;
    CHECK(devices);
    CHECK(xxemul_windows_publish_video(guest, devices) == XXEMUL_STATUS_OK);
    CHECK(xxemul_devices_get_frame(devices, &frame) && frame.format == XXEMUL_VIDEO_ARGB32);
    CHECK(frame.width == 640 && frame.height == 480);
    const uint32_t *pixels = frame.pixels;
    size_t stride = frame.stride / sizeof(*pixels);
    size_t colored = 0;
    FILE *image = path ? fopen(path, "wb") : NULL;
    if (path) CHECK(image && fprintf(image, "P6\n%u %u\n255\n", frame.width, frame.height) > 0);
    for (unsigned y = 0; y < frame.height; ++y) {
        for (unsigned x = 0; x < frame.width; ++x) {
            uint32_t value = pixels[y * stride + x];
            if (value != pixels[0]) ++colored;
            if (image) {
                unsigned char rgb[] = {(unsigned char)(value >> 16), (unsigned char)(value >> 8), (unsigned char)value};
                CHECK(fwrite(rgb, 1, sizeof(rgb), image) == sizeof(rgb));
            }
        }
    }
    CHECK(colored >= 1000);
    if (image) CHECK(fclose(image) == 0);
    xxemul_devices_destroy(devices);
}

static void pointer_click(xxemul *guest, const xxemul_windows_gui_object *target)
{
    xxemul_input_event event = {.type = XXEMUL_INPUT_POINTER_ABSOLUTE,
                                .x = target->x + target->width / 2, .y = target->y + target->height / 2};
    CHECK(xxemul_windows_device_input(guest, &event) == XXEMUL_STATUS_OK);
    event = (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1};
    CHECK(xxemul_windows_device_input(guest, &event) == XXEMUL_STATUS_OK);
    event.pressed = 0;
    CHECK(xxemul_windows_device_input(guest, &event) == XXEMUL_STATUS_OK);
}

static void test_resource_dialogs(const char *guest_path, const char *image)
{
    xxemul *guest = open_guest(guest_path);
    snapshot tree;
    char closed[XXEMUL_WINDOWS_GUI_UUID_SIZE];
    run_until(guest, XXEMUL_STATUS_INPUT_REQUIRED);
    read_snapshot(guest, &tree);
    const xxemul_windows_gui_object *window = by_title(&tree, "Resource test window");
    const xxemul_windows_gui_object *modal = by_title(&tree, "Resource modal");
    const xxemul_windows_gui_object *edit = by_id(&tree, 1001);
    const xxemul_windows_gui_object *apply = by_title(&tree, "Apply");
    CHECK(window && window->role == XXEMUL_WINDOWS_GUI_ROLE_WINDOW);
    CHECK(window->x == 40 && window->y == 35 && window->width == 560 && window->height == 390);
    const xxemul_windows_gui_object *status = by_id(&tree, 2001);
    CHECK(status && status->role == XXEMUL_WINDOWS_GUI_ROLE_LABEL && strcmp(status->title, "Created with CreateWindowEx") == 0);
    check_child(window, status);
    CHECK(modal && modal->role == XXEMUL_WINDOWS_GUI_ROLE_DIALOG && strcmp(modal->parent_uuid, window->uuid) == 0);
    CHECK(edit && edit->role == XXEMUL_WINDOWS_GUI_ROLE_EDIT && (edit->flags & XXEMUL_WINDOWS_GUI_FOCUSED));
    CHECK(apply && apply->role == XXEMUL_WINDOWS_GUI_ROLE_BUTTON);
    check_child(modal, edit);
    check_child(modal, apply);
    check_child(modal, by_title(&tree, "Enter a name, then select Apply."));
    memcpy(closed, apply->uuid, sizeof(closed));
    check_frame(guest, image);

    pointer_click(guest, edit);
    const char *name = "Ada";
    for (size_t i = 0; name[i]; ++i) {
        xxemul_input_event text = {.type = XXEMUL_INPUT_TEXT, .codepoint = (unsigned char)name[i]};
        xxemul_status status = i ? xxemul_windows_gui_input(guest, edit->uuid, &text) : xxemul_windows_device_input(guest, &text);
        CHECK(status == XXEMUL_STATUS_OK);
    }
    run_until(guest, XXEMUL_STATUS_INPUT_REQUIRED);
    read_snapshot(guest, &tree);
    CHECK(by_title(&tree, "Ada") != NULL);
    CHECK(xxemul_windows_gui_activate(guest, closed) == XXEMUL_STATUS_OK);

    run_until(guest, XXEMUL_STATUS_INPUT_REQUIRED);
    read_snapshot(guest, &tree);
    const xxemul_windows_gui_object *modeless = by_title(&tree, "Resource modeless");
    const xxemul_windows_gui_object *done = by_title(&tree, "Done");
    CHECK(modeless && modeless->role == XXEMUL_WINDOWS_GUI_ROLE_DIALOG);
    check_child(modeless, done);
    check_child(modeless, by_title(&tree, "The guest received Ada."));
    CHECK(xxemul_windows_gui_activate(guest, closed) == XXEMUL_STATUS_INVALID_ARGUMENT);
    check_frame(guest, NULL);
    pointer_click(guest, done);
    run_until(guest, XXEMUL_STATUS_HALTED);
    CHECK(xxemul_process_exit_code(guest) == 27);
    read_snapshot(guest, &tree);
    CHECK(tree.count == 0);
    xxemul_destroy(guest);
}

static void test_host_creation(const char *guest_path)
{
    xxemul *guest = open_guest(guest_path);
    char parent_id[XXEMUL_WINDOWS_GUI_UUID_SIZE], child_id[XXEMUL_WINDOWS_GUI_UUID_SIZE], checkbox_id[XXEMUL_WINDOWS_GUI_UUID_SIZE];
    const uint32_t flags = XXEMUL_WINDOWS_GUI_VISIBLE | XXEMUL_WINDOWS_GUI_ENABLED;
    xxemul_windows_gui_create_options parent = {.title = "Created by the host", .role = XXEMUL_WINDOWS_GUI_ROLE_WINDOW,
                                                 .flags = flags, .x = 40, .y = 60, .width = 320, .height = 200};
    CHECK(xxemul_windows_gui_create(guest, &parent, parent_id) == XXEMUL_STATUS_OK);
    xxemul_windows_gui_create_options child = {.parent_uuid = parent_id, .title = "Host button",
                                               .role = XXEMUL_WINDOWS_GUI_ROLE_BUTTON, .flags = flags, .control_id = 42,
                                               .x = 24, .y = 46, .width = 110, .height = 30};
    CHECK(xxemul_windows_gui_create(guest, &child, child_id) == XXEMUL_STATUS_OK);
    xxemul_windows_gui_create_options hidden = {.parent_uuid = parent_id, .title = "Hidden checkbox",
                                                .role = XXEMUL_WINDOWS_GUI_ROLE_CHECKBOX,
                                                .flags = XXEMUL_WINDOWS_GUI_ENABLED, .control_id = 43,
                                                .x = 24, .y = 80, .width = 110, .height = 30};
    CHECK(xxemul_windows_gui_create(guest, &hidden, checkbox_id) == XXEMUL_STATUS_OK);
    CHECK(xxemul_windows_gui_set_check_state(guest, child_id, 1) == XXEMUL_STATUS_INVALID_ARGUMENT);
    CHECK(xxemul_windows_gui_set_check_state(guest, checkbox_id, 2) == XXEMUL_STATUS_INVALID_ARGUMENT);
    CHECK(xxemul_windows_gui_set_check_state(guest, checkbox_id, 1) == XXEMUL_STATUS_OK);
    snapshot tree;
    read_snapshot(guest, &tree);
    const xxemul_windows_gui_object *root = by_title(&tree, parent.title);
    const xxemul_windows_gui_object *button = by_id(&tree, child.control_id);
    check_child(root, button);
    CHECK(strcmp(root->uuid, parent_id) == 0 && strcmp(button->uuid, child_id) == 0);
    CHECK(root->width == parent.width && root->height == parent.height);
    CHECK(button->x == root->x + child.x && button->y == root->y + child.y);
    CHECK(button->width == child.width && button->height == child.height);
    const xxemul_windows_gui_object *checkbox = by_id(&tree, hidden.control_id);
    CHECK(checkbox && (checkbox->flags & XXEMUL_WINDOWS_GUI_HAS_CHECK_STATE));
    CHECK(checkbox->flags & XXEMUL_WINDOWS_GUI_CHECKED);
    CHECK(!(checkbox->flags & XXEMUL_WINDOWS_GUI_VISIBLE));
    CHECK(xxemul_windows_gui_set_check_state(guest, checkbox_id, 0) == XXEMUL_STATUS_OK);
    read_snapshot(guest, &tree);
    checkbox = by_id(&tree, hidden.control_id);
    CHECK(checkbox && !(checkbox->flags & XXEMUL_WINDOWS_GUI_CHECKED));
    check_frame(guest, NULL);
    CHECK(xxemul_windows_gui_destroy(guest, parent_id) == XXEMUL_STATUS_OK);
    CHECK(xxemul_windows_gui_set_check_state(guest, checkbox_id, 1) == XXEMUL_STATUS_INVALID_ARGUMENT);
    CHECK(xxemul_windows_gui_destroy(guest, child_id) == XXEMUL_STATUS_INVALID_ARGUMENT);
    CHECK(xxemul_windows_gui_create(guest, &child, child_id) == XXEMUL_STATUS_INVALID_ARGUMENT);
    read_snapshot(guest, &tree);
    CHECK(tree.count == 0);
    xxemul_destroy(guest);
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 2;
    test_host_creation(argv[2]);
    test_resource_dialogs(argv[1], argc == 4 ? argv[3] : NULL);
    return 0;
}
