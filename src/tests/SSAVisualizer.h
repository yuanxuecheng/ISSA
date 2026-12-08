#pragma once

#include <cstdio>
#include <string>
#include <cmath>
#include "common/SpatialData2D.h"
#include "common/ChannelConfig.h"

namespace ssa {

// Render a compact ASCII visualization of SSA spatial data
inline void renderSSAtoConsole(const SpatialData2D& data, const LayerConfig& config) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  SSA 声场分析 (%s)                                         ║\n", config.name.c_str());
    printf("╠══════════════════════════════════════════════════════════════════╣\n");

    // Build a map from channel id to its vector data
    struct ChInfo {
        std::string id;
        float spl;
        float azimuth;
    };
    std::vector<ChInfo> chs;
    for (size_t i = 0; i < config.channels.size() && i < data.channelVectors.size(); ++i) {
        chs.push_back({config.channels[i].id,
                       data.channelVectors[i].spl,
                       config.channels[i].azimuth});
    }

    // Helper: format SPL compactly
    auto fmtSPL = [](float spl) -> std::string {
        if (spl <= -144.0f) return "-∞ ";
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%+.0f", spl);
        return std::string(buf);
    };

    // Print compact field diagram
    printf("║                                                                  ║\n");

    // Find C, L, R, Ls, Rs, LFE if present
    auto findCh = [&](const std::string& id) -> const ChInfo* {
        for (const auto& c : chs) {
            if (c.id == id) return &c;
        }
        return nullptr;
    };

    auto findAny = [&](const std::vector<std::string>& ids) -> const ChInfo* {
        for (const auto& id : ids) {
            for (const auto& c : chs) {
                if (c.id == id) return &c;
            }
        }
        return nullptr;
    };

    const ChInfo* cC  = findCh("C");
    const ChInfo* cL  = findCh("L");
    const ChInfo* cR  = findCh("R");
    const ChInfo* cLs = findAny({"Ls", "Lss"});
    const ChInfo* cRs = findAny({"Rs", "Rss"});
    const ChInfo* cLFE = findCh("LFE");
    const ChInfo* cLsr = findAny({"Lsr", "Lrs"});
    const ChInfo* cRsr = findAny({"Rsr", "Rrs"});

    // Row 1: C
    if (cC) {
        printf("║           C[%sdB]                                          ║\n", fmtSPL(cC->spl).c_str());
    } else {
        printf("║                                                                  ║\n");
    }
    printf("║            │                                                     ║\n");

    // Row 2-3: L --- R with DMI/PSI
    std::string lineL = cL ? ("L[" + fmtSPL(cL->spl) + "dB]") : "     ";
    std::string lineR = cR ? ("R[" + fmtSPL(cR->spl) + "dB]") : "     ";
    printf("║  %-10s├───%s                                          ║\n",
           lineL.c_str(), lineR.c_str());
    printf("║    \\      │      /                                               ║\n");

    // Row 4: DMI marker row
    // Place a crude DMI marker based on x coordinate
    int dmiCol = 32 + static_cast<int>(data.dmi.x * 8.0f);
    if (dmiCol < 4) dmiCol = 4;
    if (dmiCol > 62) dmiCol = 62;
    printf("║     \\  ");
    for (int i = 4; i < dmiCol; ++i) printf(" ");
    printf("●");
    for (int i = dmiCol + 1; i < 55; ++i) printf(" ");
    printf("  /   ◆ PSI\n");

    // Row 5: Ls --- Rs
    std::string lineLs = cLs ? (cLs->id + "[" + fmtSPL(cLs->spl) + "dB]") : "       ";
    std::string lineRs = cRs ? (cRs->id + "[" + fmtSPL(cRs->spl) + "dB]") : "       ";
    printf("║   %-11s├───%-11s                                      ║\n",
           lineLs.c_str(), lineRs.c_str());

    // Row 6: Rear surround or LFE
    if (cLsr && cRsr) {
        std::string lineLsr = cLsr->id + "[" + fmtSPL(cLsr->spl) + "dB]";
        std::string lineRsr = cRsr->id + "[" + fmtSPL(cRsr->spl) + "dB]";
        printf("║  %-10s┴───%s                                          ║\n",
               lineLsr.c_str(), lineRsr.c_str());
    } else if (cLFE) {
        printf("║            ├─LFE[%sdB]                                        ║\n", fmtSPL(cLFE->spl).c_str());
    } else {
        printf("║            │                                                     ║\n");
    }

    printf("║                                                                  ║\n");
    printf("╠══════════════════════════════════════════════════════════════════╣\n");

    // DMI & PSI values
    printf("║  DMI (声像重心):  x=%+.2f  y=%+.2f                              ║\n",
           data.dmi.x, data.dmi.y);
    printf("║  PSI (幻像声源):  position=%+.2f  width=%.2f                     ║\n",
           data.psi.position, data.psi.width);

    // Phase correlation bar for L-R
    auto itLR = data.phaseCorrelations.find("L-R");
    if (itLR != data.phaseCorrelations.end()) {
        float corr = itLR->second;
        int barLen = static_cast<int>(std::abs(corr) * 20.0f);
        const char* colorLabel = (corr > 0.5f) ? "[正相关]" :
                                 (corr < -0.5f) ? "[负相关]" : "[弱相关]";
        printf("║  L-R 相位: %+.2f ", corr);
        for (int i = 0; i < barLen; ++i) printf("█");
        for (int i = barLen; i < 20; ++i) printf("░");
        printf(" %s                         ║\n", colorLabel);
    }

    // Channel SPL bars
    printf("╠══════════════════════════════════════════════════════════════════╣\n");
    printf("║  各声道 SPL:                                                     ║\n");
    for (const auto& c : chs) {
        int barLen = 0;
        if (c.spl > -144.0f) {
            barLen = static_cast<int>((c.spl + 60.0f) / 60.0f * 24.0f);
            if (barLen < 0) barLen = 0;
            if (barLen > 24) barLen = 24;
        }
        printf("║    %-4s ", c.id.c_str());
        for (int i = 0; i < barLen; ++i) printf("█");
        for (int i = barLen; i < 24; ++i) printf("░");
        printf(" %+.0fdB                                   ║\n", c.spl);
    }
    printf("║                                                                  ║\n");
    printf("║  总 SPL:  %+.1fdB                                                ║\n", data.totalSPL);
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
}

} // namespace ssa
