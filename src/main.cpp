// pushk2pre4bf16 — split BF16 (uint16_t) array into sign / exponent / mantissa arrays.
//
// Language: C++17
// Version: 0.1.0
//
// All code comments and messages are in English (AGENTS.md and rules/*.md remain in Russian).
//
// CLI options:
//   -v / --version              print version
//   -h / --help                 print usage
//   -infile <file>              input file with raw uint16_t BF16 values (little-endian)
//   -outfile_bf16_s1 <file>     sign bit array (1 bit per value, MSB-first)
//   -outfile_bf16_s8 <file>     sign byte array (uint8_t per value)
//   -outfile_bf16_e8 <file>     exponent byte array (uint8_t per value)
//   -outfile_bf16_m8 <file>     mantissa byte array (uint8_t per value)
//   -outfile_bf16_sm8 <file>    sign + mantissa byte array (sign bit 7, mantissa bits 6-0)
//
// If no -outfile_* option is given, print BF16 count, file size and ShowUsage.
//
// BF16 bit layout (uint16_t):
//   bit 15   : sign
//   bits 14-7: exponent (8 bits)
//   bits 6-0 : mantissa (7 bits)
//
// Libraries used:
//   vhlibplatform  — verr / verrmsg, VHBits
//   vhlibargs      — VHCmdLineParser
//   vhlibfsys      — VHFSYS (ReadVectorFromFile, WriteVectorToFile, CreateNestedDir)

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

// vhlibplatform
#include <vhplatform.hpp>

// vhlibargs
#include <argsparser.hpp>

// vhlibfsys
#include <vhfsys.hpp>

using namespace VHArgsParser;

// ---------------------------------------------------------------------------
// Application info
// ---------------------------------------------------------------------------
static constexpr const char* APP_NAME = "pushk2pre4bf16";
static constexpr const char* APP_DESC =
    "Split BF16 (uint16_t) array into sign / exponent / mantissa arrays";
static constexpr int APP_VERSION_MAJOR = 0;
static constexpr int APP_VERSION_MINOR = 1;
static constexpr int APP_VERSION_PATCH = 0;

// ---------------------------------------------------------------------------
// CLI key descriptors
// ---------------------------------------------------------------------------
static std::vector<VHArgTypeBase> build_keys() {
    std::vector<VHArgTypeBase> keys;

    // Options (bool flags, no following parameter)
    keys.emplace_back(VHCLIArgOpt("-v", false, "print version"));
    keys.emplace_back(VHCLIArgOpt("--version", false, "print version"));
    keys.emplace_back(VHCLIArgOpt("-h", false, "print this help"));
    keys.emplace_back(VHCLIArgOpt("--help", false, "print this help"));

    // Filename parameters (each takes the next argument as its value)
    keys.emplace_back(VHCLIArgFile("-infile", "", "input BF16 file (raw uint16_t, little-endian)"));
    keys.emplace_back(VHCLIArgFile("-outfile_bf16_s1", "", "sign bit array (1 bit per value, MSB-first)"));
    keys.emplace_back(VHCLIArgFile("-outfile_bf16_s8", "", "sign byte array (uint8_t per value)"));
    keys.emplace_back(VHCLIArgFile("-outfile_bf16_e8", "", "exponent byte array (uint8_t per value)"));
    keys.emplace_back(VHCLIArgFile("-outfile_bf16_m8", "", "mantissa byte array (uint8_t per value)"));
    keys.emplace_back(VHCLIArgFile("-outfile_bf16_sm8", "", "sign + mantissa byte array (sign bit 7, mantissa bits 6-0)"));

    return keys;
}

static void show_version() {
    std::cout << APP_NAME << " version "
              << APP_VERSION_MAJOR << "."
              << APP_VERSION_MINOR << "."
              << APP_VERSION_PATCH << std::endl;
}

static void show_usage(const std::vector<VHArgTypeBase>& keys) {
    VHCmdLineParser parser;
    parser.setAppName(APP_NAME);
    parser.setAppDesc(APP_DESC);
    parser.ShowUsage(keys);
}

// ---------------------------------------------------------------------------
// BF16 field extraction (little-endian uint16_t)
// ---------------------------------------------------------------------------
static inline uint8_t bf16_sign(uint16_t v) {
    return static_cast<uint8_t>((v >> 15) & 0x1u);
}

static inline uint8_t bf16_exponent(uint16_t v) {
    return static_cast<uint8_t>((v >> 7) & 0xFFu);
}

static inline uint8_t bf16_mantissa(uint16_t v) {
    return static_cast<uint8_t>(v & 0x7Fu);
}

static inline uint8_t bf16_sign_mantissa(uint16_t v) {
    return static_cast<uint8_t>(((v >> 15) & 0x1u) << 7 | (v & 0x7Fu));
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    auto keys = build_keys();

    VHCmdLineParser parser;
    parser.setAppName(APP_NAME);
    parser.setAppDesc(APP_DESC);

    verr parse_rc = parser.ParseCommandLine(keys, argc, argv);
    if (parse_rc != vok) {
        // ParseCommandLine already printed ShowUsage when argc < 2.
        return static_cast<int>(parse_rc);
    }

    // No arguments at all: parser already printed ShowUsage (argc < 2).
    if (argc < 2) {
        show_version();
        return 0;
    }

    // Version / help
    if (parser.GetOpt("-v") || parser.GetOpt("--version")) {
        show_version();
        return 0;
    }
    if (parser.GetOpt("-h") || parser.GetOpt("--help")) {
        show_usage(keys);
        return 0;
    }

    // Input file (required)
    std::string infile = parser.GetFileName("-infile");
    if (infile.empty()) {
        verrmsg(1, "error: -infile is required");
        show_usage(keys);
        return 1;
    }

    // Read raw bytes from input file
    std::vector<uint8_t> raw = VHFSYS::ReadVectorFromFile(infile);
    if (raw.empty()) {
        verrmsg(1, "error: cannot read input file or file is empty: " + infile);
        return 1;
    }

    if (raw.size() % sizeof(uint16_t) != 0) {
        verrmsg(1, "error: input file size is not a multiple of uint16_t: " + infile);
        return 1;
    }

    // Interpret as little-endian uint16_t array
    std::size_t count = raw.size() / sizeof(uint16_t);
    const uint16_t* data = reinterpret_cast<const uint16_t*>(raw.data());

    // Prepare output arrays
    std::vector<uint8_t> s8(count);
    std::vector<uint8_t> e8(count);
    std::vector<uint8_t> m8(count);
    std::vector<uint8_t> sm8(count);
    std::vector<uint8_t> s1_bits(count); // 0/1 per value, will be packed MSB-first

    for (std::size_t i = 0; i < count; ++i) {
        uint16_t v = data[i];
        s8[i]  = bf16_sign(v);
        e8[i]  = bf16_exponent(v);
        m8[i]  = bf16_mantissa(v);
        sm8[i] = bf16_sign_mantissa(v);
        s1_bits[i] = s8[i];
    }

    // Which outputs are requested?
    bool out_s1  = !parser.GetFileName("-outfile_bf16_s1").empty();
    bool out_s8  = !parser.GetFileName("-outfile_bf16_s8").empty();
    bool out_e8  = !parser.GetFileName("-outfile_bf16_e8").empty();
    bool out_m8  = !parser.GetFileName("-outfile_bf16_m8").empty();
    bool out_sm8 = !parser.GetFileName("-outfile_bf16_sm8").empty();

    // No output files: show count, file size and usage
    if (!out_s1 && !out_s8 && !out_e8 && !out_m8 && !out_sm8) {
        std::cout << "BF16 count: " << count << std::endl;
        std::cout << "File size: " << raw.size() << " bytes" << std::endl;
        show_usage(keys);
        return 0;
    }

    // Ensure results directory exists when output paths are under it.
    // (The test script places outputs under results/; we create parent dirs as needed.)
    // WriteVectorToFile already creates parent directories.

    // Pack bits MSB-first for bf16_s1
    if (out_s1) {
        std::string out_s1_path = parser.GetFileName("-outfile_bf16_s1");
        std::size_t nbytes = (count + 7) / 8;
        std::vector<uint8_t> buf(nbytes, 0);

        for (std::size_t i = 0; i < count; ++i) {
            if (s1_bits[i]) {
                buf[i / 8] |= static_cast<uint8_t>(0x80u >> (i % 8)); // MSB-first
            }
        }
        verr wrc = VHFSYS::WriteVectorToFile(out_s1_path, buf);
        if (wrc != vok) {
            verrmsg(static_cast<int>(wrc), "error: cannot write " + out_s1_path);
            return 1;
        }
    }

    if (out_s8) {
        std::string out_s8_path = parser.GetFileName("-outfile_bf16_s8");
        verr wrc = VHFSYS::WriteVectorToFile(out_s8_path, s8);
        if (wrc != vok) {
            verrmsg(static_cast<int>(wrc), "error: cannot write " + out_s8_path);
            return 1;
        }
    }

    if (out_e8) {
        std::string out_e8_path = parser.GetFileName("-outfile_bf16_e8");
        verr wrc = VHFSYS::WriteVectorToFile(out_e8_path, e8);
        if (wrc != vok) {
            verrmsg(static_cast<int>(wrc), "error: cannot write " + out_e8_path);
            return 1;
        }
    }

    if (out_m8) {
        std::string out_m8_path = parser.GetFileName("-outfile_bf16_m8");
        verr wrc = VHFSYS::WriteVectorToFile(out_m8_path, m8);
        if (wrc != vok) {
            verrmsg(static_cast<int>(wrc), "error: cannot write " + out_m8_path);
            return 1;
        }
    }

    if (out_sm8) {
        std::string out_sm8_path = parser.GetFileName("-outfile_bf16_sm8");
        verr wrc = VHFSYS::WriteVectorToFile(out_sm8_path, sm8);
        if (wrc != vok) {
            verrmsg(static_cast<int>(wrc), "error: cannot write " + out_sm8_path);
            return 1;
        }
    }

    return 0;
}
