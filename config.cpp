#include "config.h"
#include "menu.h"
#include "log.h"
#include <fstream>
#include <map>
#include <string>

// معرّفة في menu.cpp على الـ global scope — لازم تفضل بره أي namespace
void MenuToggleFlag(const char* flag, bool v);

namespace {
    std::string CfgPath() { return std::string(AryaDir()) + "\\arya_cfg.json"; }

    void Collect(const char* label, const char* flag, bool* state, void* ud) {
        if (label && state) (*(std::map<std::string, bool>*)ud)[label] = *state;
    }

    struct ApplyCtx { std::map<std::string, bool> file; };

    void Apply(const char* label, const char* flag, bool* state, void* ud) {
        if (!label || !state) return;
        auto* c = (ApplyCtx*)ud;
        auto it = c->file.find(label);
        if (it == c->file.end()) return;
        bool want = it->second;
        if (*state == want) return;
        *state = want;
        if (flag) MenuToggleFlag(flag, want);
    }
}

namespace Config {
    void Save() {
        std::map<std::string, bool> m;
        Menu::ForEachToggle(Collect, &m);
        std::ofstream f(CfgPath());
        if (!f) return;
        f << "{\n";
        bool first = true;
        for (auto& kv : m) {
            if (!first) f << ",\n";
            first = false;
            std::string k;
            for (char c : kv.first) { if (c == '"') k += "\\\""; else k += c; }
            f << "  \"" << k << "\": " << (kv.second ? "true" : "false");
        }
        f << "\n}\n";
    }

    void Load() {
        std::ifstream f(CfgPath());
        if (!f) return;
        ApplyCtx c;
        std::string line;
        while (std::getline(f, line)) {
            size_t q1 = line.find('"');
            if (q1 == std::string::npos) continue;
            size_t q2 = line.rfind('"');
            if (q2 <= q1) continue;
            std::string key = line.substr(q1 + 1, q2 - q1 - 1);
            size_t colon = line.find(':', q2);
            if (colon == std::string::npos) continue;
            c.file[key] = line.find("true", colon) != std::string::npos;
        }
        Menu::ForEachToggle(Apply, &c);
    }
}