#pragma once
#include <string>

namespace Lua {
    bool Init();
    void Refresh();
    void Shutdown();
    bool Ready();
    bool Is54();
    const char* Status();

    bool Exec(const std::string& code);   // enqueue — false لو مش جاهز
    void Set(const char* flag, bool v);
    void Snapshot(std::string& esp, std::string& players, std::string& out);
}