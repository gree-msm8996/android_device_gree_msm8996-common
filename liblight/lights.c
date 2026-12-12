#define LOG_TAG "lights.gree"

#include <cutils/properties.h>
#include <errno.h>
#include <fcntl.h>
#include <hardware/lights.h>
#include <log/log.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static pthread_once_t g_init = PTHREAD_ONCE_INIT;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_last_backlight = -1;

static const char* const LCD_FILE = "/sys/class/leds/lcd-backlight/brightness";
static const char* const LCD_MAX_FILE =
    "/sys/class/leds/lcd-backlight/max_brightness";
static const char* const LCD_ALT_FILE =
    "/sys/devices/soc/900000.qcom,mdss_mdp/900000.qcom,mdss_mdp:qcom,mdss_fb_primary/leds/lcd-backlight/brightness";
static const char* const FB_BLANK_FILE = "/sys/class/graphics/fb0/blank";
static const char* const RED_LED_FILE = "/sys/class/leds/red/brightness";
static const char* const GREEN_LED_FILE = "/sys/class/leds/green/brightness";
static const char* const BLUE_LED_FILE = "/sys/class/leds/blue/brightness";
static const char* const BUTTON_FILE =
    "/sys/class/leds/button-backlight/brightness";

/*
 * Flyme sets PowerManager.BRIGHTNESS_ON = 1023, so the framework talks 10-bit
 * brightness.  The kernel panel node exposes the same range
 * (qcom,mdss-brightness-max-level = 0x3ff) and mdss_fb scales it down to the
 * panel's 8-bit DCS backlight level (qcom,mdss-dsi-bl-max-level = 0xff) with
 * rounding.  Everything in this HAL therefore stays in 10-bit domain; nothing
 * is masked with 0xff on the way through.
 */
#define LEVEL_MAX 1023

/*
 * The framework packs the brightness into the RGB bytes of light_state_t.
 * AOSP keeps only the low byte, which wraps a 10-bit value four times over the
 * slider travel, so services.jar (LightsService$LightImpl.setBrightness)
 * carries the raw 10-bit level in the low bits and marks it with 0x00400000 in
 * the red byte instead.  Recognise the marker, otherwise fall back to the
 * legacy RGB weighting so that an unpatched framework still works.
 */
#define LEVEL10_MARKER 0x00400000u
#define LEVEL10_MASK 0x000003ffu

/* Temporal smoothing: the framework pushes only a few coarse steps per
 * transition, which reads as stutter.  Interpolate at ~120 Hz instead. */
#define PROP_NO_SMOOTH "persist.vendor.lights.no_smooth"
#define TICK_US (8 * 1000)
#define MAX_STEP 32
/* Kept well below one panel step (1024/256 = 4 in the 10-bit domain) so that a
 * slow drag near the bottom of the slider is not swallowed: with a coarser
 * deadband the whole 0..20 range collapsed onto the last accepted value and the
 * slider bottom looked brighter than a slightly higher position. */
#define DEADBAND 2

static int g_target = -1;
static int g_current = -1;
static int g_thread_started = 0;
static int g_max_out = LEVEL_MAX;
static volatile int g_stop = 0;

static void init_globals(void);

static int write_int(const char* path, int value) {
    int fd = open(path, O_RDWR);
    if (fd < 0) {
        return -errno;
    }
    char buffer[20];
    int bytes = snprintf(buffer, sizeof(buffer), "%d\n", value);
    ssize_t amt = write(fd, buffer, (size_t)bytes);
    close(fd);
    return amt == -1 ? -errno : 0;
}

static int read_int(const char* path, int fallback) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return fallback;
    }
    char buffer[20];
    ssize_t amt = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);
    if (amt <= 0) {
        return fallback;
    }
    buffer[amt] = '\0';
    int value = atoi(buffer);
    return value > 0 ? value : fallback;
}

/* Caller must hold g_lock. */
static int write_level_locked(int level) {
    if (level > 0 && g_last_backlight == 0) {
        write_int(FB_BLANK_FILE, 0);
    }
    int err = write_int(LCD_FILE, level);
    if (err < 0) {
        err = write_int(LCD_ALT_FILE, level);
    }
    /*
     * Do not blank fb0 here: writing 0 to the LED already kills the backlight,
     * and blanking the display on a manual "minimum brightness" request turned
     * the panel off instead of dimming it.
     */
    g_last_backlight = level;
    return err;
}

static int rgb_to_brightness(const struct light_state_t* state) {
    int color = state->color & 0x00ffffff;
    return ((77 * ((color >> 16) & 0x00ff)) +
            (150 * ((color >> 8) & 0x00ff)) +
            (29 * (color & 0x00ff))) >> 8;
}

/* Resolve the framework's request to a 10-bit level. */
static int decode_level(const struct light_state_t* state) {
    unsigned int color = state->color & 0x00ffffffu;
    if ((color & 0x00ff0000u) == LEVEL10_MARKER) {
        return (int)(color & LEVEL10_MASK);
    }
    /* Legacy encoding: 8-bit channels, promote to the 10-bit domain. */
    return rgb_to_brightness(state) * 4;
}

/* 10-bit input -> whatever the kernel panel node exposes (0..1023 normally). */
static int scale_level(int level) {
    if (level <= 0) {
        return 0;
    }
    if (level > LEVEL_MAX) {
        level = LEVEL_MAX;
    }
    if (g_max_out == LEVEL_MAX) {
        return level;
    }
    int out = (level * g_max_out + (LEVEL_MAX / 2)) / LEVEL_MAX;
    return out > g_max_out ? g_max_out : out;
}

static void* backlight_animator(void* arg) {
    (void)arg;
    while (!g_stop) {
        pthread_mutex_lock(&g_lock);
        int target = g_target;
        int current = g_current;
        pthread_mutex_unlock(&g_lock);

        if (current < 0 || current == target) {
            usleep(TICK_US);
            continue;
        }

        int delta = target - current;
        int step = delta / 3;
        if (step == 0) {
            step = delta > 0 ? 1 : -1;
        }
        if (step > MAX_STEP) {
            step = MAX_STEP;
        }
        if (step < -MAX_STEP) {
            step = -MAX_STEP;
        }
        int next = current + step;

        pthread_mutex_lock(&g_lock);
        if (g_target == target) {
            g_current = next;
            write_level_locked(scale_level(next));
        }
        pthread_mutex_unlock(&g_lock);
    }
    return NULL;
}

static int set_light_backlight(struct light_device_t* dev,
                               const struct light_state_t* state) {
    if (!dev) {
        return -1;
    }
    int level = scale_level(decode_level(state));
    bool smooth = !property_get_bool(PROP_NO_SMOOTH, false);
    int start_thread = 0;

    pthread_mutex_lock(&g_lock);
    if (g_current < 0 || !smooth) {
        /* First call (or smoothing disabled): snap immediately. */
        g_target = level;
        g_current = level;
        write_level_locked(level);
    } else {
        int delta = level - g_target;
        if (delta > DEADBAND || delta < -DEADBAND || level == 0 ||
            g_target == 0) {
            g_target = level;
        }
        if (!g_thread_started) {
            g_thread_started = 1;
            start_thread = 1;
        }
    }
    pthread_mutex_unlock(&g_lock);

    if (start_thread) {
        pthread_t thread;
        if (pthread_create(&thread, NULL, backlight_animator, NULL) == 0) {
            pthread_detach(thread);
            ALOGI("backlight animator started (level range 0..%d, panel 0..%d)",
                  LEVEL_MAX, g_max_out);
        } else {
            pthread_mutex_lock(&g_lock);
            g_thread_started = 0;
            g_target = level;
            g_current = level;
            write_level_locked(level);
            pthread_mutex_unlock(&g_lock);
        }
    }
    return 0;
}

static int set_light_leds(struct light_device_t* dev,
                          const struct light_state_t* state) {
    if (!dev) {
        return -1;
    }
    unsigned int colorRGB = state->color & 0x00ffffff;
    int red = (colorRGB >> 16) & 0xff;
    int green = (colorRGB >> 8) & 0xff;
    int blue = colorRGB & 0xff;
    pthread_mutex_lock(&g_lock);
    write_int(RED_LED_FILE, red);
    write_int(GREEN_LED_FILE, green);
    write_int(BLUE_LED_FILE, blue);
    pthread_mutex_unlock(&g_lock);
    return 0;
}

static int set_light_buttons(struct light_device_t* dev,
                             const struct light_state_t* state) {
    if (!dev) {
        return -1;
    }
    /* PM8994 MPP4. A sysfs write, not the panel DCS path. */
    int brightness = rgb_to_brightness(state);
    pthread_mutex_lock(&g_lock);
    int err = write_int(BUTTON_FILE, brightness);
    pthread_mutex_unlock(&g_lock);
    return err;
}

static int close_lights(struct light_device_t* dev) {
    if (dev) {
        free(dev);
    }
    return 0;
}

static int open_lights(const struct hw_module_t* module, const char* name,
                       struct hw_device_t** device) {
    int (*set_light)(struct light_device_t* dev,
                     const struct light_state_t* state);

    if (0 == strcmp(LIGHT_ID_BACKLIGHT, name)) {
        set_light = set_light_backlight;
    } else if (0 == strcmp(LIGHT_ID_BATTERY, name) ||
               0 == strcmp(LIGHT_ID_NOTIFICATIONS, name) ||
               0 == strcmp(LIGHT_ID_ATTENTION, name)) {
        set_light = set_light_leds;
    } else if (0 == strcmp(LIGHT_ID_BUTTONS, name)) {
        set_light = set_light_buttons;
    } else {
        return -EINVAL;
    }

    pthread_once(&g_init, init_globals);

    struct light_device_t* dev = calloc(1, sizeof(struct light_device_t));
    if (!dev) {
        return -ENOMEM;
    }

    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.version = 0;
    dev->common.module = (struct hw_module_t*)module;
    dev->common.close = (int (*)(struct hw_device_t*))close_lights;
    dev->set_light = set_light;

    *device = (struct hw_device_t*)dev;
    return 0;
}

static void init_globals(void) {
    pthread_mutex_init(&g_lock, NULL);
    int max_out = read_int(LCD_MAX_FILE, LEVEL_MAX);
    if (max_out > 0) {
        g_max_out = max_out;
    }
    ALOGI("backlight panel max_level=%d (framework range 0..%d)", g_max_out,
          LEVEL_MAX);
}

static struct hw_module_methods_t lights_module_methods = {
    .open = open_lights,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .version_major = 1,
    .version_minor = 0,
    .id = LIGHTS_HARDWARE_MODULE_ID,
    .name = "G0215D Lights Module",
    .author = "LineageOS",
    .methods = &lights_module_methods,
};
