// Romset loading: reads a MAME-style .zip (program + melody + .svg artwork)
// and picks out each file by SHA-1, matching how LCD.emu identifies files.
#pragma once
#include <string>
#include <vector>
#include <cstdint>

struct ZipEntry { std::string name; std::vector<uint8_t> data; };

// Returns false if the file can't be read or isn't a zip.
bool readZip(const std::string& path, std::vector<ZipEntry>& out);
bool readFile(const std::string& path, std::vector<uint8_t>& out);
std::string sha1Hex(const uint8_t* data, size_t len);
