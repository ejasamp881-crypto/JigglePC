#include <mod/amlmod.h>
#include <cstdio>

MYMOD(net.custom.jiggle, JigglePC, 1.0, User)
NEEDGAME(com.rockstargames.gtasa)

struct CVector2D { float x, y; };

typedef void (*ControlGunMove_t)(void* self, CVector2D* move);
static ControlGunMove_t orig_ControlGunMove = nullptr;

static int speed = 40; // jumlah panggilan tambahan (0-40)

static const char* DEFAULT_INI =
    "CREDIT = @SugusHytam\n"
    "VERSION = 1.0\n"
    "PLATFORM = 32/64\n"
    "OFFICIAL LINK = https://whatsapp.com/channel/0029VbDb9Yl6LwHckiSc662M\n"
    "__________________________________\n"
    "SPEED = 40\n";

static void loadConfig()
{
    char path[512];
    snprintf(path, sizeof(path), "%s/JigglePC.ini", aml->GetConfigPath());

    FILE* f = fopen(path, "r");
    if (!f)
    {
        f = fopen(path, "w");
        if (f) { fputs(DEFAULT_INI, f); fclose(f); }
        return;
    }

    char line[256];
    int value;
    while (fgets(line, sizeof(line), f))
    {
        if (sscanf(line, " SPEED = %d", &value) == 1)
            speed = value < 0 ? 0 : (value > 40 ? 40 : value);
    }
    fclose(f);
}

static float snap(float v)
{
    if (v >  0.12f) return  1.0f;
    if (v < -0.12f) return -1.0f;
    return 0.0f;
}

static void hook_ControlGunMove(void* self, CVector2D* move)
{
    if (!move)
    {
        orig_ControlGunMove(self, move);
        return;
    }

    move->x = snap(move->x);
    move->y = snap(move->y);

    // 1 panggilan asli + SPEED tambahan
    for (int i = 0; i <= speed; ++i)
        orig_ControlGunMove(self, move);
}

extern "C" void OnModLoad()
{
    loadConfig();

    void* hGTASA = aml->GetLibHandle("libGTASA.so");
    if (!hGTASA) return;

    // Simbol yang sama untuk 32-bit dan 64-bit
    uintptr_t addr = aml->GetSym(hGTASA,
        "_ZN17CTaskSimpleUseGun14ControlGunMoveEP9CVector2D");
    if (!addr) return;

    aml->Hook((void*)addr, (void*)hook_ControlGunMove,
              (void**)&orig_ControlGunMove);
}
