#pragma once
#include <string>
#include <vector>

struct ID3D11Device;

enum class T : uint8_t { Btn, Chk, Sld, Cmb, Txt, Sep };
struct Feat { const char* label; const char* value; };

struct Item {
    const char* label; T type;
    const char* payload;   // action أو On
    const char* off;       // Off اختياري
    const char* flag;      // متغير لوا للتبديل
    bool* state; float* val; float min, max;
    const Feat* opts; int nopts; int* sel;
    const char* icon; const char* hint;
};

namespace Menu {
    void SetDevice(ID3D11Device*);
    void Init();
    void LoadFont();
    void Render();
    void RenderOverlay();
    void Tick();
    void Toggle();
    void RequestUnload();
    bool UnloadRequested();
    bool Open();
    void Shutdown();
    void Notify(const std::string&, int);
    int  SelPlayer();
    int  SelServerId();
    void ForEachToggle(void (*fn)(const char* label, const char* flag, bool* state, void* ud), void* ud);
}