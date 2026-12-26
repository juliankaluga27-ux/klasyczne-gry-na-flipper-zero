#include "cg.h"
#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>

typedef struct {
    FuriMutex* mutex;
    FuriMessageQueue* queue;
} App;

#define REC_PATH  APP_DATA_PATH("records.bin")
#define REC_MAGIC 0x31354743

uint32_t plat_rand(void) {
    return furi_hal_random_get();
}

// ---------- glosnik ----------
void plat_tone(int freq) {
    if(freq && !furi_hal_rtc_is_flag_set(FuriHalRtcFlagStealthMode)) {
        if(furi_hal_speaker_is_mine() || furi_hal_speaker_acquire(10))
            furi_hal_speaker_start((float)freq, 0.4f);
    } else if(furi_hal_speaker_is_mine()) {
        furi_hal_speaker_stop();
        furi_hal_speaker_release();
    }
}

// ---------- zyroskop / akcelerometr na zewnetrznym I2C (C1=SDA, C0=SCL) ----------
typedef struct {
    uint8_t who_reg, who[5], cfg_reg, cfg, data_reg;
    bool big_endian;
} Imu;
static const Imu IMUS[] = {
    {0x75, {0x68, 0x70, 0x71, 0x72, 0x98}, 0x6B, 0x00, 0x3B, true}, // MPU6050/6500/9250
    {0x00, {0xD1}, 0x7E, 0x11, 0x12, false}, // BMI160
    {0x0F, {0x69, 0x6A, 0x6C, 0x6B}, 0x10, 0x40, 0x28, false}, // LSM6DS3/DSO
};
static const Imu* imu;
static uint8_t imu_addr;

bool gyro_probe(void) {
    const FuriHalI2cBusHandle* h = &furi_hal_i2c_handle_external;
    imu = NULL;
    furi_hal_i2c_acquire(h);
    for(uint8_t a = 0x68; a <= 0x6B && !imu; a++) {
        if(!furi_hal_i2c_is_device_ready(h, a << 1, 5)) continue;
        for(size_t i = 0; i < COUNT_OF(IMUS) && !imu; i++) {
            uint8_t id = 0;
            if(!furi_hal_i2c_read_reg_8(h, a << 1, IMUS[i].who_reg, &id, 10) || !id) continue;
            for(int j = 0; j < 5; j++)
                if(IMUS[i].who[j] == id) imu = &IMUS[i];
        }
        imu_addr = a << 1;
    }
    if(imu && !furi_hal_i2c_write_reg_8(h, imu_addr, imu->cfg_reg, imu->cfg, 10)) imu = NULL;
    furi_hal_i2c_release(h);
    if(imu) furi_delay_ms(60);
    return imu != NULL;
}

bool gyro_read(float v[3]) {
    const FuriHalI2cBusHandle* h = &furi_hal_i2c_handle_external;
    uint8_t d[6];
    if(!imu) return false;
    furi_hal_i2c_acquire(h);
    bool ok = furi_hal_i2c_read_mem(h, imu_addr, imu->data_reg, d, 6, 10);
    furi_hal_i2c_release(h);
    if(!ok) return false;
    for(int i = 0; i < 3; i++) {
        uint8_t a = d[i * 2], b = d[i * 2 + 1];
        int16_t raw = (int16_t)(imu->big_endian ? (a << 8 | b) : (b << 8 | a));
        v[i] = raw / 16384.0f; // zakres +-2 g
    }
    return true;
}

// ---------- rekordy ----------
static void records(bool write, int32_t* rec) {
    struct {
        uint32_t magic;
        int32_t r[GAME_COUNT];
    } f = {REC_MAGIC, {0}};
    Storage* st = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(st);
    if(write) {
        memcpy(f.r, rec, sizeof f.r);
        if(storage_file_open(file, REC_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS))
            storage_file_write(file, &f, sizeof f);
    } else if(storage_file_open(file, REC_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        if(storage_file_read(file, &f, sizeof f) == sizeof f && f.magic == REC_MAGIC)
            memcpy(rec, f.r, sizeof f.r);
    }
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

// ---------- petla glowna ----------
static void draw_cb(Canvas* c, void* ctx) {
    App* app = ctx;
    furi_mutex_acquire(app->mutex, FuriWaitForever);
    ui_draw(c);
    furi_mutex_release(app->mutex);
}
static void input_cb(InputEvent* e, void* ctx) {
    App* app = ctx;
    // bez czekania: callback trzyma blokade viewportu
    furi_message_queue_put(app->queue, e, 0);
}

static void handle(const InputEvent* e) {
    int k;
    switch(e->key) {
    case InputKeyUp: k = KU; break;
    case InputKeyDown: k = KD; break;
    case InputKeyLeft: k = KL; break;
    case InputKeyRight: k = KR; break;
    case InputKeyOk: k = KO; break;
    case InputKeyBack: k = KB; break;
    default: return;
    }
    switch(e->type) {
    case InputTypePress:
        ui_key(k, E_PRESS);
        cg.held |= 1 << k;
        break;
    case InputTypeRelease: cg.held &= ~(1 << k); break;
    case InputTypeShort: ui_key(k, E_SHORT); break;
    case InputTypeLong: ui_key(k, E_LONG); break;
    case InputTypeRepeat: ui_key(k, E_REP); break;
    default: break;
    }
}

int32_t classic_games_app(void* p) {
    UNUSED(p);
    App app = {
        .mutex = furi_mutex_alloc(FuriMutexTypeNormal),
        .queue = furi_message_queue_alloc(32, sizeof(InputEvent)),
    };
    int32_t rec[GAME_COUNT] = {0};
    records(false, rec);
    ui_set_records(rec);
    ui_init();

    ViewPort* vp = view_port_alloc();
    view_port_draw_callback_set(vp, draw_cb, &app);
    view_port_input_callback_set(vp, input_cb, &app);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, vp, GuiLayerFullscreen);
    NotificationApp* notif = furi_record_open(RECORD_NOTIFICATION);
    notification_message(notif, &sequence_display_backlight_enforce_on);

    const uint32_t step = furi_ms_to_ticks(33);
    uint32_t next = furi_get_tick() + step;
    bool portrait = false;
    while(!ui_quit()) {
        InputEvent e;
        int32_t left = (int32_t)(next - furi_get_tick());
        if(furi_message_queue_get(app.queue, &e, left > 0 ? left : 0) == FuriStatusOk) {
            furi_mutex_acquire(app.mutex, FuriWaitForever);
            handle(&e);
            furi_mutex_release(app.mutex);
            continue;
        }
        furi_mutex_acquire(app.mutex, FuriWaitForever);
        ui_tick();
        furi_mutex_release(app.mutex);
        // Ponizsze wywolania blokuja viewport albo trwaja dlugo - nigdy pod mutexem
        ui_bg();
        if(ui_take_save(rec)) records(true, rec);
        if(ui_portrait() != portrait) {
            portrait = !portrait;
            view_port_set_orientation(
                vp, portrait ? ViewPortOrientationVertical : ViewPortOrientationHorizontal);
        }
        view_port_update(vp);
        next += step;
        if((int32_t)(next - furi_get_tick()) < 0) next = furi_get_tick() + step;
    }

    plat_tone(0);
    notification_message(notif, &sequence_display_backlight_enforce_auto);
    furi_record_close(RECORD_NOTIFICATION);
    view_port_enabled_set(vp, false);
    gui_remove_view_port(gui, vp);
    furi_record_close(RECORD_GUI);
    view_port_free(vp);
    furi_message_queue_free(app.queue);
    furi_mutex_free(app.mutex);
    return 0;
}
