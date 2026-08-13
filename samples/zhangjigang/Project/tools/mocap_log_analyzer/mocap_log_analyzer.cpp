#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <filesystem>
#include <ctime>

struct Sample
{
    std::int64_t tsMs = 0;   // parsed timestamp in milliseconds since epoch
    std::size_t lineNo = 0;  // 1-based
    std::string rawLine;
};

static inline void trimInPlace(std::string& s)
{
    auto isWs = [](unsigned char c) { return std::isspace(c) != 0; };
    while (!s.empty() && isWs(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && isWs(static_cast<unsigned char>(s[i]))) ++i;
    s.erase(0, i);
}

static bool parseBracketType(const std::string& line, std::string& outType)
{
    const auto lb = line.find('[');
    if (lb == std::string::npos) return false;
    const auto rb = line.find(']', lb + 1);
    if (rb == std::string::npos) return false;
    if (rb <= lb + 1) return false;
    outType = line.substr(lb + 1, rb - lb - 1);
    trimInPlace(outType);
    return !outType.empty();
}

static bool parseTimestampStringToMs(const std::string& timeStr, std::int64_t& outMs)
{
    // expected: "YYYY-MM-DD HH:MM:SS.mmm" (may have extra suffix like " (raw)")
    // We'll parse only the prefix.
    if (timeStr.size() < 23) return false;

    // Find the dot that starts milliseconds
    const auto dot = timeStr.find('.');
    if (dot == std::string::npos || dot + 3 >= timeStr.size()) return false;

    auto parseInt = [](const std::string& s, std::size_t pos, std::size_t len, int& out) {
        if (pos + len > s.size()) return false;
        int v = 0;
        for (std::size_t i = 0; i < len; ++i) {
            const char c = s[pos + i];
            if (c < '0' || c > '9') return false;
            v = v * 10 + (c - '0');
        }
        out = v;
        return true;
    };

    int Y, M, D, h, m, s, ms;
    if (!parseInt(timeStr, 0, 4, Y)) return false;
    if (timeStr[4] != '-') return false;
    if (!parseInt(timeStr, 5, 2, M)) return false;
    if (timeStr[7] != '-') return false;
    if (!parseInt(timeStr, 8, 2, D)) return false;
    if (timeStr[10] != ' ') return false;
    if (!parseInt(timeStr, 11, 2, h)) return false;
    if (timeStr[13] != ':') return false;
    if (!parseInt(timeStr, 14, 2, m)) return false;
    if (timeStr[16] != ':') return false;
    if (!parseInt(timeStr, 17, 2, s)) return false;
    if (timeStr[19] != '.') return false;
    if (!parseInt(timeStr, 20, 3, ms)) return false;

    std::tm tmv{};
    tmv.tm_year = Y - 1900;
    tmv.tm_mon = M - 1;
    tmv.tm_mday = D;
    tmv.tm_hour = h;
    tmv.tm_min = m;
    tmv.tm_sec = s;

    // Note: mktime interprets tm as *local time*. Your log printing uses localtime, so this is consistent.
    const std::time_t tt = std::mktime(&tmv);
    if (tt == static_cast<std::time_t>(-1)) return false;

    outMs = static_cast<std::int64_t>(tt) * 1000 + ms;
    return true;
}

// New: parse epoch_us=N (microseconds) into milliseconds
static bool parseEpochUsFromLine(const std::string& line, std::int64_t& outMs)
{
    const std::string key = "epoch_us=";
    auto pos = line.find(key);
    if (pos == std::string::npos) return false;
    pos += key.size();
    std::size_t i = pos;
    // accept digits
    while (i < line.size() && (line[i] >= '0' && line[i] <= '9')) ++i;
    if (i == pos) return false;
    std::string num = line.substr(pos, i - pos);
    try {
        long long epochUs = std::stoll(num);
        outMs = static_cast<std::int64_t>(epochUs / 1000LL);
        return true;
    } catch (...) {
        return false;
    }
}

// New: parse timecode=seconds.fraction (seconds as double) into milliseconds
static bool parseTimecodeFromLine(const std::string& line, std::int64_t& outMs)
{
    const std::string key = "timecode=";
    auto pos = line.find(key);
    if (pos == std::string::npos) return false;
    pos += key.size();
    // accept digits, optional sign, decimal point, and exponent
    std::size_t i = pos;
    bool seenDigit = false;
    while (i < line.size()) {
        char c = line[i];
        if ((c >= '0' && c <= '9') || c == '.' || c == '+' || c == '-' || c == 'e' || c == 'E') {
            if (c >= '0' && c <= '9') seenDigit = true;
            ++i;
            continue;
        }
        break;
    }
    if (!seenDigit || i == pos) return false;
    std::string num = line.substr(pos, i - pos);
    try {
        long double seconds = std::stold(num);
        long double ms = seconds * 1000.0L;
        // round to nearest millisecond
        long long msi = static_cast<long long>(std::llround(ms));
        outMs = static_cast<std::int64_t>(msi);
        return true;
    } catch (...) {
        return false;
    }
}

static bool extractTimestampMsFromLine(const std::string& line, std::int64_t& outMs)
{
    // First try explicit human-readable Timestamp:
    const std::string key = "Timestamp:";
    auto pos = line.find(key);
    if (pos != std::string::npos) {
        std::size_t start = pos + key.size();
        while (start < line.size() && std::isspace(static_cast<unsigned char>(line[start]))) ++start;
        if (start < line.size()) {
            const std::string tsPrefix = line.substr(start, std::min<std::size_t>(64, line.size() - start));
            if (parseTimestampStringToMs(tsPrefix, outMs)) return true;
        }
    }

    // Next try timecode=seconds.fraction
    if (parseTimecodeFromLine(line, outMs)) return true;

    // Fallback: try epoch_us=... format (microseconds)
    if (parseEpochUsFromLine(line, outMs)) return true;

    return false;
}

struct Stats
{
    std::size_t n = 0;
    double mean = 0.0;
    double stddev = 0.0;
    double min = 0.0;
    double max = 0.0;
};

static Stats computeStats(const std::vector<double>& values)
{
    Stats st{};
    st.n = values.size();
    if (values.empty()) return st;

    double sum = 0.0;
    st.min = std::numeric_limits<double>::infinity();
    st.max = -std::numeric_limits<double>::infinity();
    for (double v : values) {
        sum += v;
        st.min = std::min(st.min, v);
        st.max = std::max(st.max, v);
    }
    st.mean = sum / static_cast<double>(values.size());

    double var = 0.0;
    for (double v : values) {
        const double d = v - st.mean;
        var += d * d;
    }
    var /= static_cast<double>(values.size());
    st.stddev = std::sqrt(var);
    return st;
}

// helper: format milliseconds since epoch to local time string "YYYY-MM-DD HH:MM:SS.mmm"
static std::string formatMsToLocal(std::int64_t ms)
{
    if (ms <= 0) return std::string("----");
    std::time_t secs = static_cast<std::time_t>(ms / 1000);
    uint32_t msec = static_cast<uint32_t>(ms % 1000);
    std::tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &secs);
#else
    localtime_r(&secs, &tmv);
#endif
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d.%03u",
        tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
        tmv.tm_hour, tmv.tm_min, tmv.tm_sec,
        msec);
    return std::string(buf);
}

int main(int argc, char** argv)
{
    std::string path;
    double userThresholdMs = 0.0; // optional user override (not used for detection per request)

    if (argc >= 2) {
        path = argv[1];
        if (argc >= 3) {
            double v = std::atof(argv[2]);
            if (v > 0) userThresholdMs = v;
        }
    } else {
        std::cout << "请输入日志文件路径：";
        std::getline(std::cin, path);
        trimInPlace(path);

        if (path.empty()) {
            std::cerr << "未提供路径。\n";
            return 2;
        }

        if (userThresholdMs > 0.0) {
            std::cout << "注意：用户提供的阈值将被忽略；每种类型的阈值 = 平均值 + 3*标准差\n";
        }
    }

    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "无法打开文件: " << path << "\n";
        return 1;

    }

    std::map<std::string, std::vector<Sample>> byType;

    std::string line;
    std::size_t lineNo = 0;

    // State for parsing Record blocks
    bool inRecord = false;
    std::string recordHeader; // store the "Record ..." line
    std::string pendingType;
    long long pendingEpochUs = 0;
    std::size_t pendingLineNo = 0;

    while (std::getline(in, line)) {
        ++lineNo;

        // Trim left for easier checks
        std::string ltrim = line;
        trimInPlace(ltrim);

        // Detect start of a Record block
        if (ltrim.rfind("Record ", 0) == 0) {
            // If previous record had a timestamp but no type, push it as generic "Record"
            if (pendingEpochUs > 0) {
                std::int64_t tsMs = static_cast<std::int64_t>(pendingEpochUs / 1000LL);
                std::string typeName = pendingType.empty() ? std::string("Record") : pendingType;
                byType[typeName].push_back(Sample{tsMs, pendingLineNo, recordHeader});
            }
            inRecord = true;
            recordHeader = ltrim; // store header (trimmed)
            pendingType.clear();
            pendingEpochUs = 0;
            pendingLineNo = lineNo;
            continue;
        }

        if (inRecord) {
            // try to parse a 'timestamp=' field (microseconds)
            const std::string tsKey = "timestamp=";
            auto p = ltrim.find(tsKey);
            if (p != std::string::npos) {
                std::size_t pos = p + tsKey.size();
                std::size_t i = pos;
                while (i < ltrim.size() && std::isdigit(static_cast<unsigned char>(ltrim[i]))) ++i;
                if (i > pos) {
                    std::string num = ltrim.substr(pos, i - pos);
                    try {
                        pendingEpochUs = std::stoll(num);
                    } catch (...) { pendingEpochUs = 0; }
                }
            }

            // try to parse layout[0] type=...(<Name>)
            const std::string layoutKey = "layout[0] type=";
            auto q = ltrim.find(layoutKey);
            if (q != std::string::npos) {
                // find '(' and ')'
                auto lp = ltrim.find('(', q + layoutKey.size());
                auto rp = ltrim.find(')', (lp==std::string::npos)?(q+layoutKey.size()):lp);
                if (lp != std::string::npos && rp != std::string::npos && rp > lp + 1) {
                    pendingType = ltrim.substr(lp + 1, rp - lp - 1);
                    trimInPlace(pendingType);
                }
            }

            // if we have both, create sample
            if (pendingEpochUs > 0 && !pendingType.empty()) {
                std::int64_t tsMs = static_cast<std::int64_t>(pendingEpochUs / 1000LL);
                // rawLine keep header + maybe timestamp info
                std::string raw = recordHeader + " | " + ltrim;
                byType[pendingType].push_back(Sample{tsMs, pendingLineNo, raw});
                // reset for next record
                inRecord = false;
                recordHeader.clear();
                pendingType.clear();
                pendingEpochUs = 0;
                pendingLineNo = 0;
            }

            continue; // processed this line as part of record
        }

        // Non-record lines: existing behavior (bracket-based)
        std::string type;
        if (!parseBracketType(line, type)) continue;

        // Special-case: NowTimes printed by the client (local Now timestamp)
        // e.g. "[RigidBody] NowTimes: 2026-03-16 09:12:37.907"
        const std::string nowKey = "NowTimes:";
        auto nowPos = line.find(nowKey);
        if (nowPos != std::string::npos) {
            // parse the human-readable datetime after NowTimes:
            std::size_t start = nowPos + nowKey.size();
            while (start < line.size() && std::isspace(static_cast<unsigned char>(line[start]))) ++start;
            if (start < line.size()) {
                std::string tsPrefix = line.substr(start, std::min<std::size_t>(64, line.size() - start));
                std::int64_t tsMs = 0;
                if (parseTimestampStringToMs(tsPrefix, tsMs)) {
                    std::string nowType = type + std::string("_Now");
                    byType[nowType].push_back(Sample{tsMs, lineNo, line});
                    continue; // done with this line
                }
            }
        }

        std::int64_t tsMs = 0;
        if (!extractTimestampMsFromLine(line, tsMs)) continue;

        byType[type].push_back(Sample{tsMs, lineNo, line});
    }

    // End of file: if a pending record remains with timestamp, push it
    if (inRecord && pendingEpochUs > 0) {
        std::int64_t tsMs = static_cast<std::int64_t>(pendingEpochUs / 1000LL);
        std::string typeName = pendingType.empty() ? std::string("Record") : pendingType;
        byType[typeName].push_back(Sample{tsMs, pendingLineNo, recordHeader});
    }

    if (byType.empty()) {
        std::cout << "未发现包含时间戳的行。\n";
        return 0;
    }

    // Prepare output file path: same directory, filename <orig>_analysis.txt
    std::filesystem::path p(path);
    std::string outFilename = p.stem().string() + std::string("_analysis.txt");
    std::filesystem::path outPath = p.parent_path() / outFilename;
    std::ofstream out(outPath);
    if (!out.is_open()) {
        std::cerr << "无法创建输出文件: " << outPath << "\n";
        // continue but only print to console
    }

    auto printBoth = [&](const std::string& s) {
        std::cout << s;
        if (out.is_open()) out << s;
    };

    printBoth("文件: " + path + "\n");
    printBoth("识别到类型数: " + std::to_string(byType.size()) + "\n");
    printBoth("每种类型的阈值 = 平均值 + 3*标准差（忽略用户提供的阈值）\n\n");

    for (auto& kv : byType) {
        const std::string& type = kv.first;
        const auto& samples = kv.second;

        std::ostringstream ss;
        ss << "========== " << type << " ==========" << "\n";
        ss << "帧数: " << samples.size() << "\n";
        if (samples.size() < 2) {
            ss << "样本不足，无法计算帧间隔。\n\n";
            printBoth(ss.str());
            continue;
        }

        // first pass: collect dts
        std::vector<double> dts;
        dts.reserve(samples.size() - 1);
        for (std::size_t i = 1; i < samples.size(); ++i) {
            const auto& a = samples[i - 1];
            const auto& b = samples[i];
            const double dt = static_cast<double>(b.tsMs - a.tsMs);
            dts.push_back(dt);
        }

        const Stats st = computeStats(dts);
        double threshold = st.mean + 3.0 * st.stddev;

        // second pass: detect anomalies using computed threshold
        std::size_t rollbackCount = 0;
        std::size_t bigJumpCount = 0;
        struct Anomaly { std::size_t linePrev; std::size_t lineCur; double dt; std::string prev; std::string cur; std::int64_t prevTsMs; std::int64_t curTsMs; };
        std::vector<Anomaly> rollbacks;
        std::vector<Anomaly> bigJumps;

        for (std::size_t i = 1; i < samples.size(); ++i) {
            const auto& a = samples[i - 1];
            const auto& b = samples[i];
            const double dt = static_cast<double>(b.tsMs - a.tsMs);
            if (dt < 0) {
                ++rollbackCount;
                rollbacks.push_back(Anomaly{a.lineNo, b.lineNo, dt, a.rawLine, b.rawLine, a.tsMs, b.tsMs});
            }
            if (std::fabs(dt) > threshold) {
                ++bigJumpCount;
                bigJumps.push_back(Anomaly{a.lineNo, b.lineNo, dt, a.rawLine, b.rawLine, a.tsMs, b.tsMs});
            }
        }

        ss << std::fixed << std::setprecision(3);
        ss << "帧间隔(ms)：平均=" << st.mean << "  标准差=" << st.stddev
           << "  最小=" << st.min << "  最大=" << st.max << "\n";
        ss << "计算得到的阈值 (平均+3*标准差)：" << threshold << " ms\n";
        ss << "回退异常(dt<0)：" << rollbackCount << "\n";
        ss << "大跳异常(|dt|>阈值)：" << bigJumpCount << "\n";

        if (!rollbacks.empty()) {
            ss << "-- 回退异常详情 --\n";
            for (const auto& an : rollbacks) {
                ss << "  行号 " << an.linePrev << " -> " << an.lineCur << "  dt=" << an.dt << " ms\n";
                ss << "    上一行时间: " << formatMsToLocal(an.prevTsMs) << " (" << an.prevTsMs << ")\n";
                ss << "    上一行: " << an.prev << "\n";
                ss << "    当前行时间: " << formatMsToLocal(an.curTsMs) << " (" << an.curTsMs << ")\n";
                ss << "    当前行: " << an.cur << "\n";
            }
        }

        if (!bigJumps.empty()) {
            ss << "-- 大跳异常详情 --\n";
            for (const auto& an : bigJumps) {
                ss << "  行号 " << an.linePrev << " -> " << an.lineCur << "  dt=" << an.dt << " ms\n";
                ss << "    上一行时间: " << formatMsToLocal(an.prevTsMs) << " (" << an.prevTsMs << ")\n";
                ss << "    上一行: " << an.prev << "\n";
                ss << "    当前行时间: " << formatMsToLocal(an.curTsMs) << " (" << an.curTsMs << ")\n";
                ss << "    当前行: " << an.cur << "\n";
            }
        }

        ss << "\n";
        printBoth(ss.str());
    }

    if (out.is_open()) {
        out.close();
        std::cout << "分析结果已写入: " << outPath.string() << "\n";
    }

    return 0;
}
