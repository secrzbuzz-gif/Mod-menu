// PLS mod: speed, unlimited stamina, timer freeze (offline use only)
// Offsets/RVAs are for ONE exact game version (dumped with Il2CppDumper).
#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <android/log.h>
#include <unordered_map>
#include "And64InlineHook.hpp"

#define TAG "plsmod"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

static const uintptr_t RVA_MOTOR_LOOP      = 0xDFF08C; // PlayerMotor.Loop()
static const uintptr_t RVA_GAME_DOTIME     = 0xD6C4FC; // GameSystem.DoTime()
static const uintptr_t RVA_IS_USER_CONTROL = 0xDE3E5C; // BasePlayer.get_isUserControl()

// PlayerMotor field offsets
static const int OFF_MAX_SPRINT = 0x4C;
static const int OFF_JOG        = 0x50;
static const int OFF_RUN        = 0x54;
static const int OFF_SPRINT     = 0x58;
static const int OFF_PLAYER     = 0x60;

static volatile float g_speed   = 1.0f;
static volatile bool  g_stamina = false;
static volatile bool  g_freeze  = false;

typedef void (*VoidFn)(void*, void*);
typedef bool (*BoolFn)(void*, void*);
static VoidFn orig_Loop   = nullptr;
static VoidFn orig_DoTime = nullptr;
static BoolFn fn_isUser   = nullptr;

struct Saved { bool saved; float jog, run, sprint, maxSprint; };
static std::unordered_map<void*, Saved> g_saved;

static void hk_Loop(void* self, void* mi) {
    if (self && fn_isUser) {
        char* b = (char*)self;
        void* player = *(void**)(b + OFF_PLAYER);
        if (player) {
            Saved& s = g_saved[self];
            if (!s.saved) {
                s.jog = *(float*)(b + OFF_JOG);
                s.run = *(float*)(b + OFF_RUN);
                s.sprint = *(float*)(b + OFF_SPRINT);
                s.maxSprint = *(float*)(b + OFF_MAX_SPRINT);
                s.saved = true;
            }
            bool user = fn_isUser(player, nullptr);
            float m = user ? g_speed : 1.0f;
            *(float*)(b + OFF_JOG)    = s.jog * m;
            *(float*)(b + OFF_RUN)    = s.run * m;
            *(float*)(b + OFF_SPRINT) = s.sprint * m;
            *(float*)(b + OFF_MAX_SPRINT) = (user && g_stamina) ? 1000000.0f : s.maxSprint;
        }
    }
    orig_Loop(self, mi);
}

static void hk_DoTime(void* self, void* mi) {
    if (g_freeze) return;
    orig_DoTime(self, mi);
}

static uintptr_t find_base(const char* name) {
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return 0;
    char line[512];
    uintptr_t base = 0;
    while (fgets(line, sizeof line, f)) {
        if (strstr(line, name)) { base = (uintptr_t)strtoull(line, nullptr, 16); break; }
    }
    fclose(f);
    return base;
}

static void* init_thread(void*) {
    uintptr_t base = 0;
    for (int i = 0; i < 120 && !base; i++) {
        base = find_base("libil2cpp.so");
        if (!base) sleep(1);
    }
    if (!base) { LOGI("libil2cpp.so not found"); return nullptr; }
    sleep(5); // let the game finish starting
    LOGI("il2cpp base = %p", (void*)base);
    fn_isUser = (BoolFn)(base + RVA_IS_USER_CONTROL);
    A64HookFunction((void*)(base + RVA_MOTOR_LOOP),  (void*)hk_Loop,   (void**)&orig_Loop);
    A64HookFunction((void*)(base + RVA_GAME_DOTIME), (void*)hk_DoTime, (void**)&orig_DoTime);
    LOGI("hooks installed");
    return nullptr;
}

extern "C" JNIEXPORT jint JNI_OnLoad(JavaVM*, void*) {
    pthread_t t;
    pthread_create(&t, nullptr, init_thread, nullptr);
    return JNI_VERSION_1_6;
}

extern "C" JNIEXPORT void JNICALL Java_com_plsmod_Menu_nSetSpeed(JNIEnv*, jclass, jfloat v) { g_speed = v; }
extern "C" JNIEXPORT void JNICALL Java_com_plsmod_Menu_nSetStamina(JNIEnv*, jclass, jboolean on) { g_stamina = on; }
extern "C" JNIEXPORT void JNICALL Java_com_plsmod_Menu_nSetFreeze(JNIEnv*, jclass, jboolean on) { g_freeze = on; }
