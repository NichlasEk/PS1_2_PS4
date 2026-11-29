#include "runtime.h"

FILE* ps4_diagnostics;
const char* game_log_name();

// Orbis starts a title without the desktop command line. The stage directory
// produced by build.py mirrors the layout under /app0.
int recompiled_main(int argc, char** argv);
int main() {
#ifdef GAME_DISC
    const std::string base = std::string("/data/") + game_log_name();
    const std::string log_path = base + ".log";
    std::rename(log_path.c_str(), (base + ".previous.log").c_str());
    ps4_diagnostics = std::fopen(log_path.c_str(), "w");
    if (ps4_diagnostics) {
        std::fprintf(ps4_diagnostics, "%s startup\n", game_log_name());
        std::fflush(ps4_diagnostics);
    }
    if (!cd_open("/app0/disc.bin")) {
        std::fprintf(stderr, "Cannot open /app0/disc.bin\n");
        return 1;
    }
#endif
    char program[] = "psx";
    char flag[] = "--exe";
    char path[] = "/app0/boot.exe";
    char* args[] = {program, flag, path, nullptr};
    return recompiled_main(3, args);
}
