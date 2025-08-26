#pragma once
#include <iostream>
#include <vector>
#include <fstream>
#include <cstdint>
#include <vector>
#include <cmath>
#include <cstdio>

namespace HamArc {

const uint16_t kMaxFileName = 256;
const uint8_t kMaxFileSize = 8;

struct Arguments {
    bool create;
    std::string file;
    bool list;
    bool extract;
    bool append;
    bool erase;
    bool concatenate;
    std::vector<std::string> files;
    uint8_t block_size;
    uint8_t hamming_block_size;
};

class HamArc {
public:
    HamArc();

    bool& GetLinkToCreate();
    std::string& GetLinkToFile();
    bool& GetLinkToList();
    bool& GetLinkToExtract();
    bool& GetLinkToAppend();
    bool& GetLinkToErase();
    bool& GetLinkToConcatenate();
    uint8_t& GetLinkToBlockSize();
    std::vector<std::string>& GetLinkToFiles();

    void Run();

    void Create(const std::string& arch_name);
    [[nodiscard]] std::vector<std::string> List(const std::string& arch_name) const;
    void PrintList(const std::string& arch_name) const;
    void Extract(const std::string& arch_name, const std::vector<std::string>& extracted_files) const;
    void Append(const std::string& arch_name, const std::vector<std::string>& added_files, std::ios_base::openmode mode=std::ios::out);
    void Erase(const std::string& arch_name, const std::vector<std::string>& deleted_files);
    void Concatenate(const std::string& arch_dest_name, const std::vector<std::string>& concatenated_archives);

    std::vector<bool> Encode(std::vector<bool> data);
    [[nodiscard]] std::vector<bool> Decode(std::vector<bool> data) const;
    [[nodiscard]] uint8_t CalculateParity(std::vector<bool> bitset, uint8_t bit_num) const;

    char* ReadArch(std::ifstream& arch, uint32_t pos, uint32_t len) const;

    void CollectVector(uint8_t data, std::ofstream& outfile);
    void PushBuffer(std::ofstream& outfile);

    static void OpenArch(std::ofstream& outfile, const std::string_view & arch_name, std::ios_base::openmode mode=std::ios::out);
    static void OpenArch(std::ifstream& infile, const std::string_view& arch_name, std::ios_base::openmode mode=std::ios::in);

    static std::fstream::pos_type GetFileSize(const std::string& file_name);
    static std::fstream::pos_type GetArchSize(const std::string_view& arch_name);

    static bool IsContain(const std::string& file_name, const std::vector<std::string>& files);

    static void DeleteFiles(const std::vector<std::string>& files);
private:
    Arguments arguments_;

    std::vector<bool> buffer_;
    uint8_t bool_buffer_size_ = 0;
};
}