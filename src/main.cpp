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
//   -outfile_bf16_sm8 <file>    sign + mantissa byte array (sign in bit 7, mantissa in bits 6-0)
//
// If no -outfile_* option is given, print BF16 count, file size and ShowUsage.
//
// BF16 bit layout (uint16_t):
//   bit 15   : sign
//   bits 14-7: exponent (8 bits)
//   bits 6-0 : mantissa (7 bits)
//
// Note: vhlibplatform / vhlibargs / vhlibfsys submodules are expected in
// src/submodules/. This stub uses the C++ standard library until the
// submodule APIs are integrated.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Placeholder error helpers (to be replaced by vhlibplatform verr / verrmsg)
// ---------------------------------------------------------------------------
[[noreturn]] static void verr(int eval, const char* msg) {
    std::cerr << "error: " << msg << std::endl;
    std::exit(eval);
}

static void verrmsg(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    std::cerr << "error: ";
    vfprintf(stderr, fmt, ap);
    std::cerr << std::endl;
    va_end(ap);
}

// ---------------------------------------------------------------------------
// CLI parsing (stub — to be replaced by vhlibargs)
// ---------------------------------------------------------------------------
struct Options {
    bool help = false;
    bool version = false;
    std::string infile;
    std::string out_s1;
    std::string out_s8;
    std::string out_e8;
    std::string out_m8;
    std::string out_sm8;
};

static void show_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [options]\n"
              << "Options:\n"
              << "  -v, --version               print version\n"
              << "  -h, --help                  print this help\n"
              << "  -infile <file>              input BF16 file (raw uint16_t, little-endian)\n"
              << "  -outfile_bf16_s1 <file>     sign bit array (1 bit per value, MSB-first)\n"
              << "  -outfile_bf16_s8 <file>     sign byte array (uint8_t per value)\n"
              << "  -outfile_bf16_e8 <file>     exponent byte array (uint8_t per value)\n"
              << "  -outfile_bf16_m8 <file>     mantissa byte array (uint8_t per value)\n"
              << "  -outfile_bf16_sm8 <file>    sign + mantissa byte array (sign bit 7, mantissa bits 6-0)\n";
}

static Options parse_args(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-v" || arg == "--version") {
            opt.version = true;
        } else if (arg == "-h" || arg == "--help") {
            opt.help = true;
        } else if (arg == "-infile") {
            if (i + 1 < argc) opt.infile = argv[++i];
            else verr(2, "missing argument for -infile");
        } else if (arg == "-outfile_bf16_s1") {
            if (i + 1 < argc) opt.out_s1 = argv[++i];
            else verr(2, "missing argument for -outfile_bf16_s1");
        } else if (arg == "-outfile_bf16_s8") {
            if (i + 1 < argc) opt.out_s8 = argv[++i];
            else verr(2, "missing argument for -outfile_bf16_s8");
        } else if (arg == "-outfile_bf16_e8") {
            if (i + 1 < argc) opt.out_e8 = argv[++i];
            else verr(2, "missing argument for -outfile_bf16_e8");
        } else if (arg == "-outfile_bf16_m8") {
            if (i + 1 < argc) opt.out_m8 = argv[++i];
            else verr(2, "missing argument for -outfile_bf16_m8");
        } else if (arg == "-outfile_bf16_sm8") {
            if (i + 1 < argc) opt.out_sm8 = argv[++i];
            else verr(2, "missing argument for -outfile_bf16_sm8");
        } else {
            verrmsg("unknown option: %s", arg.c_str());
            show_usage(argv[0]);
            std::exit(2);
        }
    }
    return opt;
}

// ---------------------------------------------------------------------------
// BF16 field extraction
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
// File helpers
// ---------------------------------------------------------------------------
static std::vector<uint16_t> read_bf16_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        verrmsg("cannot open input file: %s", path.c_str());
        std::exit(2);
    }

    // Determine file size
    in.seekg(0, std::ios::end);
    std::streamsize size = in.tellg();
    in.seekg(0, std::ios::beg);

    if (size % sizeof(uint16_t) != 0) {
        verrmsg("input file size is not a multiple of uint16_t: %s", path.c_str());
        std::exit(2);
    }

    std::vector<uint16_t> data(size / sizeof(uint16_t));
    if (!data.empty()) {
        in.read(reinterpret_cast<char*>(data.data()), size);
    }
    return data;
}

static void write_bytes(const std::string& path, const uint8_t* data, std::size_t count) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        verrmsg("cannot open output file: %s", path.c_str());
        std::exit(2);
    }
    out.write(reinterpret_cast<const char*>(data), count);
}

static void write_bits_msb(const std::string& path, const std::vector<uint8_t>& bits) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        verrmsg("cannot open output file: %s", path.c_str());
        std::exit(2);
    }

    std::size_t n = bits.size();
    std::size_t nbytes = (n + 7) / 8;
    std::vector<uint8_t> buf(nbytes, 0);

    for (std::size_t i = 0; i < n; ++i) {
        if (bits[i]) {
            buf[i / 8] |= static_cast<uint8_t>(0x80u >> (i % 8)); // MSB-first
        }
    }
    out.write(reinterpret_cast<const char*>(buf.data()), nbytes);
}

int main(int argc, char** argv) {
    Options opt = parse_args(argc, argv);

    if (opt.version) {
        std::cout << "pushk2pre4bf16 version 0.1.0" << std::endl;
        return 0;
    }

    if (opt.help) {
        show_usage(argv[0]);
        return 0;
    }

    if (opt.infile.empty()) {
        verr(2, "-infile is required");
    }

    auto data = read_bf16_file(opt.infile);
    std::size_t count = data.size();

    bool any_out = !opt.out_s1.empty() || !opt.out_s8.empty() ||
                   !opt.out_e8.empty() || !opt.out_m8.empty() ||
                   !opt.out_sm8.empty();

    if (!any_out) {
        std::cout << "BF16 count: " << count << std::endl;
        std::cout << "File size: " << count * sizeof(uint16_t) << " bytes" << std::endl;
        show_usage(argv[0]);
        return 0;
    }

    // Prepare output arrays
    std::vector<uint8_t> s8(count);
    std::vector<uint8_t> e8(count);
    std::vector<uint8_t> m8(count);
    std::vector<uint8_t> sm8(count);
    std::vector<uint8_t> s1_bits(count);

    for (std::size_t i = 0; i < count; ++i) {
        uint16_t v = data[i];
        s8[i] = bf16_sign(v);
        e8[i] = bf16_exponent(v);
        m8[i] = bf16_mantissa(v);
        sm8[i] = bf16_sign_mantissa(v);
        s1_bits[i] = s8[i];
    }

    if (!opt.out_s1.empty()) {
        write_bits_msb(opt.out_s1, s1_bits);
    }
    if (!opt.out_s8.empty()) {
        write_bytes(opt.out_s8, s8.data(), count);
    }
    if (!opt.out_e8.empty()) {
        write_bytes(opt.out_e8, e8.data(), count);
    }
    if (!opt.out_m8.empty()) {
        write_bytes(opt.out_m8, m8.data(), count);
    }
    if (!opt.out_sm8.empty()) {
        write_bytes(opt.out_sm8, sm8.data(), count);
    }

    return 0;
}
