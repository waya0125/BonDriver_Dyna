// SPDX-License-Identifier: MIT
// Copyright (c) 2026 waya0125
#include "Crypto.hpp"
#include "DyudDevice.hpp"
#include "bondriver_common/Multi2.hpp"
#include "bondriver_common/Settler.hpp"
#include "StreamAligner.hpp"

#include <array>
#include <cassert>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

void TestDefaultKeyAESVector() {
    const uint8_t encrypted[128] = {
        0x36, 0x8a, 0xca, 0x88, 0xeb, 0x54, 0x1c, 0x32, 0xc9, 0x54, 0x9c, 0x3a, 0x6e, 0xf3, 0xfd, 0xc2,
        0x9b, 0x56, 0x38, 0xf4, 0x51, 0x24, 0xd7, 0xd0, 0x79, 0x15, 0x32, 0xf5, 0x52, 0x39, 0x14, 0x14,
        0xed, 0x34, 0x08, 0xe4, 0x6b, 0xe8, 0xdc, 0xa4, 0x3e, 0x8c, 0x6a, 0xf8, 0xe7, 0xef, 0x5f, 0x84,
        0x25, 0x65, 0x2d, 0xec, 0x7f, 0x0d, 0xeb, 0x40, 0x51, 0x38, 0xd9, 0xe1, 0x1d, 0xfe, 0x24, 0x17,
        0xa4, 0x00, 0xf0, 0x1c, 0xf0, 0x42, 0x89, 0xaa, 0x9b, 0xd1, 0x01, 0x83, 0x81, 0x65, 0x0d, 0x03,
        0xcc, 0x73, 0x7d, 0x32, 0xcf, 0x3b, 0x2c, 0x9b, 0x09, 0x73, 0xf3, 0xba, 0x86, 0x62, 0xdd, 0xcb,
        0xcc, 0x73, 0x7d, 0x32, 0xcf, 0x3b, 0x2c, 0x9b, 0x09, 0x73, 0xf3, 0xba, 0x86, 0x62, 0xdd, 0xcb,
        0xa8, 0xf4, 0x2b, 0xb4, 0x7a, 0x40, 0x39, 0xb5, 0x0e, 0x77, 0x19, 0x44, 0x87, 0x0c, 0x8b, 0xbe,
    };
    const uint8_t want[128] = {
        0x00, 0x1c, 0x23, 0x8d, 0xc0, 0xd0, 0x00, 0x00, 0x00, 0x00, 0x01, 0x70, 0x6b, 0xa3, 0x00, 0x07,
        0xde, 0xd1, 0x00, 0x0a, 0xce, 0xd4, 0x60, 0x00, 0x00, 0x13, 0x00, 0x0a, 0xce, 0xd4, 0xb8, 0x8c,
        0x69, 0x47, 0x81, 0x3c, 0x4c, 0x00, 0x3b, 0x0f, 0xb2, 0xca, 0x2b, 0xef, 0xd6, 0x21, 0x43, 0x95,
        0x52, 0x06, 0x3f, 0xe3, 0xa5, 0x73, 0x48, 0xdb, 0x49, 0x1d, 0x9e, 0xce, 0x7b, 0x18, 0xaf, 0xde,
        0xf8, 0x60, 0x77, 0x15, 0xbb, 0xf8, 0xdc, 0x95, 0x57, 0xf2, 0x95, 0x76, 0xc1, 0x68, 0x57, 0x73,
        0xf0, 0xca, 0x06, 0xff, 0x83, 0x00, 0x8f, 0xc1, 0x1f, 0xf0, 0x97, 0x9a, 0x05, 0x86, 0x5d, 0xab,
        0xf0, 0xca, 0x06, 0xff, 0x83, 0x00, 0x8f, 0xc1, 0x1f, 0xf0, 0x97, 0x9a, 0x05, 0x86, 0x5d, 0xab,
        0xed, 0x29, 0x30, 0x54, 0x65, 0x8b, 0xe7, 0x71, 0x76, 0x54, 0x04, 0xe1, 0xf9, 0xff, 0x12, 0x56,
    };

    dyna::CmdCipher c;
    std::array<uint8_t, 128> got{};
    std::string err;
    assert(c.DecryptResponse(encrypted, 128, got, &err));
    assert(std::memcmp(got.data(), want, 128) == 0);
}

void TestCmdCipherKeySwitch() {
    dyna::CmdCipher c;
    const uint8_t init_cmd[] = {
        0x0f, 0xf0, 0xe0, 0x20, 0x00, 0x00, 0x00, 0x00, 0x23, 0x8d, 0xc0, 0xd0, 0x0e, 0xd0, 0x38, 0x75,
        0xe8, 0x38, 0xdf, 0xeb, 0x33, 0x7d, 0x39, 0x52, 0xe3, 0x78, 0xeb, 0xd1, 0xb7, 0x84, 0xef, 0x65,
        0x00, 0x9a,
    };
    std::array<uint8_t, 132> enc_init{};
    assert(c.EncryptCommand(init_cmd, sizeof(init_cmd), enc_init));
    assert(enc_init[0] == 0x0f && enc_init[1] == 0xf0);

    const uint8_t fw_cmd[] = {0x1f, 0xf0, 0x9f, 0x04, 0x00, 0x00, 0x00, 0x00};
    std::array<uint8_t, 132> enc_fw{};
    assert(c.EncryptCommand(fw_cmd, sizeof(fw_cmd), enc_fw));

    dyna::AesBlock blk;
    blk.SetKey128(init_cmd + 16);
    uint8_t dec[128]{};
    for (size_t off = 0; off < 128; off += 16) {
        blk.DecryptBlock(enc_fw.data() + 2 + off, dec + off);
    }
    assert(std::memcmp(dec, fw_cmd + 2, 6) == 0);
}

void TestXORCipherRoundTrip() {
    dyna::XORCipher x;
    x.SetKey(dyna::kSessionXORKey.data(), dyna::kSessionXORKey.size());

    std::vector<uint8_t> orig(188, 0);
    orig[0] = 0x47;
    orig[1] = 0x21; // priority=1, PID=0x0100
    orig[2] = 0x00;
    orig[3] = 0x80; // scrambling=2
    for (size_t i = 4; i < 188; ++i) orig[i] = uint8_t(i * 7);

    auto pkt = orig;
    x.Crypt(pkt.data() + 4, pkt.data() + 4, 128);
    x.DecryptPacket(pkt.data(), pkt.size());
    assert((pkt[1] & 0x20) == 0);
    assert(std::memcmp(pkt.data() + 4, orig.data() + 4, 184) == 0);
}

void TestSettler() {
    bondriver_common::Settler s(3, 100);
    std::vector<uint8_t> pkts(188 * 4, 0);
    // pkt 0: PAT (PID 0, CC 0)
    pkts[0] = 0x47; pkts[1] = 0x00; pkts[2] = 0x00; pkts[3] = 0x10;
    // pkt 1: PID 0x100, CC 0
    pkts[188] = 0x47; pkts[189] = 0x01; pkts[190] = 0x00; pkts[191] = 0x10;
    // pkt 2: PID 0x100, CC 1
    pkts[376] = 0x47; pkts[377] = 0x01; pkts[378] = 0x00; pkts[379] = 0x11;
    // pkt 3: PID 0x100, CC 2
    pkts[564] = 0x47; pkts[565] = 0x01; pkts[566] = 0x00; pkts[567] = 0x12;

    auto out = s.Feed(pkts.data(), pkts.size());
    assert(s.Settled());
    assert(!s.GaveUp());
    assert(out.size() == pkts.size());
}

void TestFrequency() {
    uint32_t f = 0;
    assert(dyna::ChannelToFrequencyKHz(21, false, f) && f == 521143);
    assert(dyna::ChannelToFrequencyKHz(1, false, f) && f == 93143);
    assert(dyna::ChannelToFrequencyKHz(13, true, f) && f == 111143);
    assert(!dyna::ChannelToFrequencyKHz(99, false, f));
}

void TestMulti2RoundTrip() {
    uint8_t sys_key[32];
    uint8_t cbc[8];
    uint8_t ks[16];
    for (int i = 0; i < 32; ++i) sys_key[i] = uint8_t(0x10 + i);
    for (int i = 0; i < 8; ++i) cbc[i] = uint8_t(0x80 + i);
    for (int i = 0; i < 16; ++i) ks[i] = uint8_t(0xa0 + i);

    bondriver_common::Multi2Cipher m(sys_key, cbc, 4);
    m.SetScrambleKey(ks);
    assert(m.Keyed());

    std::vector<uint8_t> orig(184);
    for (size_t i = 0; i < orig.size(); ++i) orig[i] = uint8_t(i * 13 + 5);
    auto buf = orig;
    m.Encrypt(2, buf.data(), buf.size());
    assert(std::memcmp(buf.data(), orig.data(), orig.size()) != 0);
    m.Decrypt(2, buf.data(), buf.size());
    assert(std::memcmp(buf.data(), orig.data(), orig.size()) == 0);
}

void TestFirmwareVersion() {
    dyna::FirmwareVersion fw1022{1, 0, 2, 2};
    dyna::FirmwareVersion fw1052{1, 0, 5, 2};
    dyna::FirmwareVersion fw1053{1, 0, 5, 3};
    assert(!fw1022.NeedsNewInit() && !fw1022.IsXorBypassed());
    assert(fw1052.NeedsNewInit() && !fw1052.IsXorBypassed());
    assert(fw1053.NeedsNewInit() && fw1053.IsXorBypassed());
}

void TestParseDeviceIndex() {
    assert(dyna::ParseDeviceIndex(L"0", 0) == 0);
    assert(dyna::ParseDeviceIndex(L"2", 0) == 2);
    assert(dyna::ParseDeviceIndex(L" 1", 0) == 1);
    assert(dyna::ParseDeviceIndex(L"-1", 0) == -1);
    assert(dyna::ParseDeviceIndex(L"-5", 0) == -1);
    assert(dyna::ParseDeviceIndex(L"", 0) == 0);
    assert(dyna::ParseDeviceIndex(L"abc", 0) == 0);
    assert(dyna::ParseDeviceIndex(nullptr, 3) == 3);
    assert(dyna::ParseDeviceIndex(L"99999", 0) == 0);
}

void TestChooseStreamUrbSize() {
    constexpr size_t kDef = 24064; // DyudDevice::kStreamUrbSize（Windows 専用ヘッダー部のため値で持つ）
    // HighSpeed Bulk 512: 従来値 24064 (= 47 * 512 = 128 * 188) のまま
    assert(dyna::ChooseStreamUrbSize(512, kDef) == 24064);
    // FullSpeed Bulk 64: lcm(188,64)=3008 の倍数で 24064 以下 → 24064
    assert(dyna::ChooseStreamUrbSize(64, kDef) == 24064);
    // SuperSpeed Bulk 1024: lcm=48128 > target → lcm 1 個分
    assert(dyna::ChooseStreamUrbSize(1024, kDef) == 48128);
    // 取得失敗（0）は target のまま
    assert(dyna::ChooseStreamUrbSize(0, kDef) == kDef);
    // 半端な値でも 188 と mps の倍数になる
    const size_t v = dyna::ChooseStreamUrbSize(500, kDef);
    assert(v % 188 == 0 && v % 500 == 0 && v <= kDef);
}

} // namespace

int main() {
    TestDefaultKeyAESVector();
    TestCmdCipherKeySwitch();
    TestXORCipherRoundTrip();
    TestSettler();
    TestFrequency();
    TestMulti2RoundTrip();
    TestFirmwareVersion();
    TestParseDeviceIndex();
    TestChooseStreamUrbSize();
    std::cout << "ALL CORE TESTS PASSED\n";
    return 0;
}
