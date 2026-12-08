#include "JsonConfigParser.h"
#include <cctype>
#include <cstring>

namespace ssa {

bool JsonConfigParser::parse(const std::string& jsonText, ChannelConfig& outConfig) {
    m_ptr = jsonText.c_str();
    m_end = m_ptr + jsonText.size();
    m_error.clear();
    outConfig = ChannelConfig();
    skipWhitespace();
    if (!parseObject(outConfig)) {
        return false;
    }
    skipWhitespace();
    if (m_ptr != m_end) {
        m_error = "Unexpected trailing data";
        return false;
    }
    return true;
}

void JsonConfigParser::skipWhitespace() {
    while (m_ptr < m_end && std::isspace(static_cast<unsigned char>(*m_ptr))) {
        ++m_ptr;
    }
}

bool JsonConfigParser::peek(char& c) const {
    if (m_ptr >= m_end) return false;
    c = *m_ptr;
    return true;
}

char JsonConfigParser::advance() {
    if (m_ptr >= m_end) return '\0';
    return *m_ptr++;
}

bool JsonConfigParser::expectChar(char c) {
    skipWhitespace();
    if (m_ptr >= m_end || *m_ptr != c) {
        m_error = std::string("Expected '") + c + "'";
        return false;
    }
    ++m_ptr;
    return true;
}

bool JsonConfigParser::parseString(std::string& out) {
    skipWhitespace();
    if (!expectChar('"')) return false;
    out.clear();
    while (m_ptr < m_end && *m_ptr != '"') {
        if (*m_ptr == '\\') {
            ++m_ptr;
            if (m_ptr >= m_end) { m_error = "Unterminated string escape"; return false; }
            char esc = advance();
            switch (esc) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                default: out.push_back(esc); break;
            }
        } else {
            out.push_back(advance());
        }
    }
    if (!expectChar('"')) { m_error = "Unterminated string"; return false; }
    return true;
}

bool JsonConfigParser::parseNumber(float& out) {
    skipWhitespace();
    const char* start = m_ptr;
    if (m_ptr < m_end && (*m_ptr == '-' || *m_ptr == '+')) ++m_ptr;
    while (m_ptr < m_end && std::isdigit(static_cast<unsigned char>(*m_ptr))) ++m_ptr;
    if (m_ptr < m_end && *m_ptr == '.') {
        ++m_ptr;
        while (m_ptr < m_end && std::isdigit(static_cast<unsigned char>(*m_ptr))) ++m_ptr;
    }
    if (m_ptr < m_end && (*m_ptr == 'e' || *m_ptr == 'E')) {
        ++m_ptr;
        if (m_ptr < m_end && (*m_ptr == '-' || *m_ptr == '+')) ++m_ptr;
        while (m_ptr < m_end && std::isdigit(static_cast<unsigned char>(*m_ptr))) ++m_ptr;
    }
    if (m_ptr == start) { m_error = "Expected number"; return false; }
    out = static_cast<float>(std::strtod(start, nullptr));
    return true;
}

bool JsonConfigParser::matchLiteral(const char* literal) {
    skipWhitespace();
    size_t len = std::strlen(literal);
    if (static_cast<size_t>(m_end - m_ptr) < len) return false;
    if (std::strncmp(m_ptr, literal, len) == 0) {
        m_ptr += len;
        return true;
    }
    return false;
}

bool JsonConfigParser::parseObject(ChannelConfig& cfg) {
    if (!expectChar('{')) return false;
    while (true) {
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        std::string key;
        if (!parseString(key)) return false;
        if (!expectChar(':')) return false;
        if (key == "schema_version") {
            if (!parseString(cfg.schemaVersion)) return false;
        } else if (key == "format") {
            if (!parseString(cfg.format)) return false;
        } else if (key == "standard") {
            if (!parseString(cfg.standard)) return false;
        } else if (key == "annex") {
            if (!parseString(cfg.annex)) return false;
        } else if (key == "channel_weighting") {
            if (!parseString(cfg.channelWeighting)) return false;
        } else if (key == "layers") {
            if (!parseLayers(cfg)) return false;
        } else {
            // Skip unknown value
            skipWhitespace();
            if (m_ptr < m_end && *m_ptr == '"') {
                std::string dummy; if (!parseString(dummy)) return false;
            } else if (m_ptr < m_end && (*m_ptr == '-' || std::isdigit(static_cast<unsigned char>(*m_ptr)))) {
                float dummy; if (!parseNumber(dummy)) return false;
            } else if (m_ptr < m_end && *m_ptr == '{') {
                ChannelConfig dummyCfg;
                if (!parseObject(dummyCfg)) return false;
            } else if (m_ptr < m_end && *m_ptr == '[') {
                skipWhitespace(); ++m_ptr;
                while (true) {
                    skipWhitespace();
                    if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
                    skipWhitespace();
                    if (m_ptr < m_end && *m_ptr == '"') { std::string d; parseString(d); }
                    else if (m_ptr < m_end && (*m_ptr == '-' || std::isdigit(static_cast<unsigned char>(*m_ptr)))) { float d; parseNumber(d); }
                    else break;
                    skipWhitespace();
                    if (m_ptr < m_end && *m_ptr == ',') ++m_ptr;
                    else if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
                    else break;
                }
            } else {
                // try true/false/null
                if (matchLiteral("true") || matchLiteral("false") || matchLiteral("null")) {
                    // ok
                } else {
                    m_error = "Unknown value type";
                    return false;
                }
            }
        }
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ',') { ++m_ptr; continue; }
        else if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        else { m_error = "Expected ',' or '}' in object"; return false; }
    }
    return true;
}

bool JsonConfigParser::parseLayers(ChannelConfig& cfg) {
    if (!expectChar('{')) return false;
    while (true) {
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        std::string layerKey;
        if (!parseString(layerKey)) return false;
        if (!expectChar(':')) return false;
        LayerConfig layer;
        if (!parseLayer(layer)) return false;
        cfg.layers[layerKey] = std::move(layer);
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ',') { ++m_ptr; continue; }
        else if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        else { m_error = "Expected ',' or '}' in layers"; return false; }
    }
    return true;
}

bool JsonConfigParser::parseLayer(LayerConfig& layer) {
    if (!expectChar('{')) return false;
    while (true) {
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        std::string key;
        if (!parseString(key)) return false;
        if (!expectChar(':')) return false;
        if (key == "name") {
            if (!parseString(layer.name)) return false;
        } else if (key == "channels") {
            if (!parseChannels(layer)) return false;
        } else if (key == "phantom_pairs") {
            if (!parsePhantomPairs(layer)) return false;
        } else {
            // skip
            skipWhitespace();
            if (m_ptr < m_end && *m_ptr == '"') { std::string d; parseString(d); }
            else if (m_ptr < m_end && (*m_ptr == '-' || std::isdigit(static_cast<unsigned char>(*m_ptr)))) { float d; parseNumber(d); }
            else if (m_ptr < m_end && *m_ptr == '[') {
                skipWhitespace(); ++m_ptr;
                while (true) {
                    skipWhitespace();
                    if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
                    if (m_ptr < m_end && *m_ptr == '"') { std::string d; parseString(d); }
                    else if (m_ptr < m_end && (*m_ptr == '-' || std::isdigit(static_cast<unsigned char>(*m_ptr)))) { float d; parseNumber(d); }
                    skipWhitespace();
                    if (m_ptr < m_end && *m_ptr == ',') ++m_ptr;
                    else if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
                    else break;
                }
            }
        }
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ',') { ++m_ptr; continue; }
        else if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        else { m_error = "Expected ',' or '}' in layer"; return false; }
    }
    return true;
}

bool JsonConfigParser::parseChannels(LayerConfig& layer) {
    if (!expectChar('[')) return false;
    while (true) {
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
        ChannelInfo info;
        if (!parseChannelInfo(info)) return false;
        layer.channels.push_back(std::move(info));
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ',') { ++m_ptr; continue; }
        else if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
        else { m_error = "Expected ',' or ']' in channels"; return false; }
    }
    return true;
}

bool JsonConfigParser::parseChannelInfo(ChannelInfo& info) {
    if (!expectChar('{')) return false;
    while (true) {
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        std::string key;
        if (!parseString(key)) return false;
        if (!expectChar(':')) return false;
        if (key == "id") {
            if (!parseString(info.id)) return false;
        } else if (key == "name") {
            if (!parseString(info.name)) return false;
        } else if (key == "azimuth") {
            if (!parseNumber(info.azimuth)) return false;
        } else if (key == "elevation") {
            if (!parseNumber(info.elevation)) return false;
        } else if (key == "type") {
            if (!parseString(info.type)) return false;
        } else {
            skipWhitespace();
            if (m_ptr < m_end && *m_ptr == '"') { std::string d; parseString(d); }
            else if (m_ptr < m_end && (*m_ptr == '-' || std::isdigit(static_cast<unsigned char>(*m_ptr)))) { float d; parseNumber(d); }
        }
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ',') { ++m_ptr; continue; }
        else if (m_ptr < m_end && *m_ptr == '}') { ++m_ptr; break; }
        else { m_error = "Expected ',' or '}' in channel info"; return false; }
    }
    return true;
}

bool JsonConfigParser::parsePhantomPairs(LayerConfig& layer) {
    if (!expectChar('[')) return false;
    while (true) {
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
        if (!expectChar('[')) return false;
        std::string first, second;
        if (!parseString(first)) return false;
        if (!expectChar(',')) return false;
        if (!parseString(second)) return false;
        if (!expectChar(']')) return false;
        layer.phantomPairs.emplace_back(first, second);
        skipWhitespace();
        if (m_ptr < m_end && *m_ptr == ',') { ++m_ptr; continue; }
        else if (m_ptr < m_end && *m_ptr == ']') { ++m_ptr; break; }
        else { m_error = "Expected ',' or ']' in phantom_pairs"; return false; }
    }
    return true;
}

} // namespace ssa
