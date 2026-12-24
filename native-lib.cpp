#include <jni.h>
#include <unistd.h>
#include <sys/mman.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

// Offsets exatos do seu Melon Sandbox (arm64-v8a)
#define OFFSET_TRY_TAKE_DAMAGE  0x5E2568C  // 1: Imortalidade (retorna false)
#define OFFSET_BULLET_DAMAGE    0x533DB64  // 2: Super Dano (31.0f)
#define OFFSET_GET_GRAVITY      0x60B836C  // 3: Gravidade Zero (retorna false)

// Bytes originais para restaurar quando desligar cada Switch
uint8_t orig_Damage[8]  = {0};
uint8_t orig_Bullet[8]  = {0};
uint8_t orig_Gravity[8] = {0};

bool saved_Damage  = false;
bool saved_Bullet  = false;
bool saved_Gravity = false;

uintptr_t getLibBase(const char* libName) {
    FILE *fp = fopen("/proc/self/maps", "r");
    if (!fp) return 0;
    char line[512];
    uintptr_t base = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, libName)) {
            base = strtoull(line, NULL, 16);
            break;
        }
    }
    fclose(fp);
    return base;
}

void patchMemory(uintptr_t addr, const uint8_t* bytes, size_t len) {
    uintptr_t pageStart = addr & ~(sysconf(_SC_PAGESIZE) - 1);
    mprotect((void*)pageStart, sysconf(_SC_PAGESIZE) * 2, PROT_READ | PROT_WRITE | PROT_EXEC);
    memcpy((void*)addr, bytes, len);
    __builtin___clear_cache((char*)addr, (char*)(addr + len));
}

extern "C" JNIEXPORT void JNICALL
Java_com_melon_modmenu_FloatingMenu_ativarFuncao(JNIEnv *env, jclass clazz, jint id, jboolean ativo) {
    uintptr_t base = getLibBase("libil2cpp.so");
    if (base == 0) return;

    // 1: Imortalidade (ARM64: MOV W0, #0 ; RET)
    if (id == 1) {
        uintptr_t target = base + OFFSET_TRY_TAKE_DAMAGE;
        if (!saved_Damage) {
            memcpy(orig_Damage, (void*)target, 8);
            saved_Damage = true;
        }
        if (ativo) {
            uint8_t patch[8] = {0x00, 0x00, 0x80, 0x52, 0xC0, 0x03, 0x5F, 0xD6};
            patchMemory(target, patch, 8);
        } else {
            patchMemory(target, orig_Damage, 8);
        }
    }

    // 2: Super Dano em Fragmentos/Granadas (ARM64: FMOV S0, #31.0 ; RET)
    if (id == 2) {
        uintptr_t target = base + OFFSET_BULLET_DAMAGE;
        if (!saved_Bullet) {
            memcpy(orig_Bullet, (void*)target, 8);
            saved_Bullet = true;
        }
        if (ativo) {
            uint8_t patch[8] = {0x00, 0xF0, 0x27, 0x1E, 0xC0, 0x03, 0x5F, 0xD6};
            patchMemory(target, patch, 8);
        } else {
            patchMemory(target, orig_Bullet, 8);
        }
    }

    // 3: Gravidade Zero (ARM64: MOV W0, #0 ; RET)
    if (id == 3) {
        uintptr_t target = base + OFFSET_GET_GRAVITY;
        if (!saved_Gravity) {
            memcpy(orig_Gravity, (void*)target, 8);
            saved_Gravity = true;
        }
        if (ativo) {
            uint8_t patch[8] = {0x00, 0x00, 0x80, 0x52, 0xC0, 0x03, 0x5F, 0xD6};
            patchMemory(target, patch, 8);
        } else {
            patchMemory(target, orig_Gravity, 8);
        }
    }
}
