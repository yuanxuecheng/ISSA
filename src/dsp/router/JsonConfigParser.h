#pragma once

#include "common/ChannelConfig.h"
#include <string>

namespace ssa {

// Minimal JSON parser for channel configuration (zero external dependencies)
class JsonConfigParser {
public:
    bool parse(const std::string& jsonText, ChannelConfig& outConfig);
    std::string getLastError() const { return m_error; }

private:
    const char* m_ptr = nullptr;
    const char* m_end = nullptr;
    std::string m_error;

    void skipWhitespace();
    bool parseObject(ChannelConfig& cfg);
    bool parseLayers(ChannelConfig& cfg);
    bool parseLayer(LayerConfig& layer);
    bool parseChannels(LayerConfig& layer);
    bool parseChannelInfo(ChannelInfo& info);
    bool parsePhantomPairs(LayerConfig& layer);
    bool expectChar(char c);
    bool parseString(std::string& out);
    bool parseNumber(float& out);
    bool matchLiteral(const char* literal);

    bool peek(char& c) const;
    char advance();
};

} // namespace ssa
