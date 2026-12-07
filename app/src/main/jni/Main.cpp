#include <list>
#include <vector>
#include <cstring>
#include <pthread.h>
#include <thread>
#include <atomic>
#include <string>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include "dobby.h"

// ===== GhAzx Mod =====
std::atomic<bool> infAP(false);
std::atomic<bool> noSpend(false);
std::atomic<int> reqMoney(0), reqAP(0), reqFav(0), reqSat(0);
std::atomic<int> reqBody(0), reqMind(0), reqSpirit(0);

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Category_Otomatis"),
            OBFUSCATE("Toggle_AP tidak terbatas"),
            OBFUSCATE("Toggle_Uang tidak berkurang"),
            OBFUSCATE("Category_Tambah sumber daya"),
            OBFUSCATE("Button_+10000 Uang"),
            OBFUSCATE("Button_+10 AP"),
            OBFUSCATE("Button_+10 Favorability"),
            OBFUSCATE("Button_+20 Kepuasan"),
            OBFUSCATE("Category_Naik level"),
            OBFUSCATE("Button_Body"),
            OBFUSCATE("Button_Mind"),
            OBFUSCATE("Button_Spirit"),
            OBFUSCATE("ButtonLink_Website GhAzx_https://ghzxgamesy.vercel.app/")
    };

    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

#define targetLibName OBFUSCATE("libil2cpp.so")

void Changes(JNIEnv *env, jclass clazz, jobject obj, jint featNum, jstring featName, jint value, jlong Lvalue, jboolean boolean, jstring text) {
    switch (featNum) {
        case 0: infAP = boolean; break;
        case 1: noSpend = boolean; break;
        case 2: reqMoney++; break;
        case 3: reqAP++; break;
        case 4: reqFav++; break;
        case 5: reqSat++; break;
        case 6: reqBody++; break;
        case 7: reqMind++; break;
        case 8: reqSpirit++; break;
        default: break;
    }
}

// ===== Fungsi game: PlayerDataManager =====
void (*AddMoney_f)(void *self, int v);
void (*AddAP_f)(void *self, int v);
void (*AddFav_f)(void *self, float v);
void (*AddSat_f)(void *self, float v);
void (*BodyLv_f)(void *self);
void (*MindLv_f)(void *self);
void (*SpiritLv_f)(void *self);

// Update: jalan di thread utama game, "instance" = PlayerDataManager
void (*old_Update)(void *instance);
void hk_Update(void *instance) {
    if (instance != nullptr) {
        int n;
        if ((n = reqMoney.exchange(0)) > 0) while (n--) AddMoney_f(instance, 10000);
        if ((n = reqAP.exchange(0)) > 0)    while (n--) AddAP_f(instance, 10);
        if ((n = reqFav.exchange(0)) > 0)   while (n--) AddFav_f(instance, 10.0f);
        if ((n = reqSat.exchange(0)) > 0)   while (n--) AddSat_f(instance, 20.0f);
        if ((n = reqBody.exchange(0)) > 0)  while (n--) BodyLv_f(instance);
        if ((n = reqMind.exchange(0)) > 0)  while (n--) MindLv_f(instance);
        if ((n = reqSpirit.exchange(0)) > 0) while (n--) SpiritLv_f(instance);
    }
    old_Update(instance);
}

bool (*old_UseActionEnergy)(void *instance, int v);
bool hk_UseActionEnergy(void *instance, int v) {
    if (infAP) return true;
    return old_UseActionEnergy(instance, v);
}

void (*old_SubMoney)(void *instance, int v);
void hk_SubMoney(void *instance, int v) {
    if (noSpend) return;
    old_SubMoney(instance, v);
}

void (*old_SubActionEnergy)(void *instance, int v);
void hk_SubActionEnergy(void *instance, int v) {
    if (infAP) return;
    old_SubActionEnergy(instance, v);
}

void hack_thread() {
    while (!isLibraryLoaded(targetLibName)) {
        sleep(1);
    }

#if defined(__aarch64__)
    AddMoney_f = (void (*)(void *, int)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1AD22F4"));
    AddAP_f    = (void (*)(void *, int)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1AD014C"));
    AddFav_f   = (void (*)(void *, float)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1AD02E4"));
    AddSat_f   = (void (*)(void *, float)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1AD0714"));
    BodyLv_f   = (void (*)(void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1AD08C4"));
    MindLv_f   = (void (*)(void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1AD0900"));
    SpiritLv_f = (void (*)(void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x1AD093C"));

    HOOK(targetLibName, "0x1AC88A0", hk_Update, old_Update);
    HOOK(targetLibName, "0x1ACFE64", hk_UseActionEnergy, old_UseActionEnergy);
    HOOK(targetLibName, "0x1ACF3D0", hk_SubMoney, old_SubMoney);
    HOOK(targetLibName, "0x1ACFF0C", hk_SubActionEnergy, old_SubActionEnergy);
#elif defined(__arm__)
#endif

    LOGI(OBFUSCATE("Done"));
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread).detach();
}
