#include "HamArc.h"

HamArc::HamArc::HamArc() {
    arguments_.create = false;
    arguments_.list = false;
    arguments_.extract = false;
    arguments_.append = false;
    arguments_.erase = false;
    arguments_.concatenate = false;
    arguments_.files = std::vector<std::string>(0);
    arguments_.block_size = 8;
    arguments_.hamming_block_size = arguments_.block_size + static_cast<uint8_t>(trunc(log2(arguments_.block_size))) + 1;
    buffer_ = std::vector<bool>(arguments_.block_size * 8, false);
}

bool& HamArc::HamArc::GetLinkToCreate() {
    return arguments_.create;
}

std::string& HamArc::HamArc::GetLinkToFile() {
    return arguments_.file;
}

bool& HamArc::HamArc::GetLinkToList() {
    return arguments_.list;
}

bool& HamArc::HamArc::GetLinkToExtract() {
    return arguments_.extract;
}

bool& HamArc::HamArc::GetLinkToAppend() {
    return arguments_.append;
}

bool& HamArc::HamArc::GetLinkToErase() {
    return arguments_.erase;
}

bool& HamArc::HamArc::GetLinkToConcatenate() {
    return arguments_.concatenate;
}

uint8_t &HamArc::HamArc::GetLinkToBlockSize() {
    return arguments_.block_size;
}

std::vector<std::string>& HamArc::HamArc::GetLinkToFiles() {
    return arguments_.files;
}

void HamArc::HamArc::Run() {
    if (!arguments_.file.length()) {
        std::cerr << "No archive name" << std::endl;;
        exit(EXIT_FAILURE);
    }

    arguments_.hamming_block_size = arguments_.block_size + static_cast<uint8_t>(trunc(log2(arguments_.block_size))) + 1;

    buffer_ = std::vector<bool>(arguments_.block_size * 8, false);

    bool is_more_than_zero_commands = false;

    if (arguments_.create) {
        Create(arguments_.file);

        if (!arguments_.files.empty()) {
            Append(arguments_.file, arguments_.files);
        }

        is_more_than_zero_commands = true;
    }

    if (arguments_.list) {
        if (is_more_than_zero_commands) {
            std::cerr << "Use only one command" << std::endl;;
            exit(EXIT_FAILURE);
        }

        PrintList(arguments_.file);

        is_more_than_zero_commands = true;
    }

    if (arguments_.extract) {
        if (is_more_than_zero_commands) {
            std::cerr << "Use only one command" << std::endl;;
            exit(EXIT_FAILURE);
        }

        Extract(arguments_.file, arguments_.files);

        is_more_than_zero_commands = true;
    }

    if (arguments_.append) {
        if (arguments_.files.empty()) {
            std::cerr << "No paths or file names" << std::endl;;
            exit(EXIT_FAILURE);
        }
        if (is_more_than_zero_commands) {
            std::cerr << "Use only one command" << std::endl;;
            exit(EXIT_FAILURE);
        }

        Append(arguments_.file, arguments_.files, std::ios::app);

        is_more_than_zero_commands = true;
    }

    if (arguments_.erase) {
        if (arguments_.files.empty()) {
            std::cerr << "No paths or file names" << std::endl;;
            exit(EXIT_FAILURE);
        }
        if (is_more_than_zero_commands) {
            std::cerr << "Use only one command" << std::endl;;
            exit(EXIT_FAILURE);
        }

        Erase(arguments_.file, arguments_.files);

        is_more_than_zero_commands = true;
    }

    if (arguments_.concatenate) {
        if (arguments_.files.empty()) {
            std::cerr << "No paths or archive names" << std::endl;;
            exit(EXIT_FAILURE);
        }
        if (is_more_than_zero_commands) {
            std::cerr << "Use only one command" << std::endl;;
            exit(EXIT_FAILURE);
        }

        Concatenate(arguments_.file, arguments_.files);

        is_more_than_zero_commands = true;
    }

    if (!is_more_than_zero_commands) {
        std::cerr << "There is no command" << std::endl;;
        exit(EXIT_FAILURE);
    }
}


void HamArc::HamArc::Create(const std::string& arch_name) {
    std::ofstream new_arch;
    OpenArch(new_arch, arch_name);
    new_arch.close();
}

std::vector<std::string> HamArc::HamArc::List(const std::string& arch_name) const {
    std::ifstream this_arch;
    OpenArch(this_arch, arch_name);

    std::vector<std::string> list;

    if (!this_arch) {
        return {};
    }

    uint64_t arch_size = GetArchSize(arch_name);

    uint64_t pos = 0;

    uint32_t len_file_name = ((kMaxFileName + arguments_.block_size - 1) / arguments_.block_size) * arguments_.hamming_block_size;
    uint32_t decoded_len_file_name = ((kMaxFileName + arguments_.block_size - 1) / arguments_.block_size) * arguments_.block_size;
    uint32_t len_file_size = ((kMaxFileSize + arguments_.block_size - 1) / arguments_.block_size) * arguments_.hamming_block_size;
    uint32_t decoded_len_file_size = ((kMaxFileSize + arguments_.block_size - 1) / arguments_.block_size) * arguments_.block_size;

    char* char_buffer;
    uint64_t next_file_size;

    uint64_t filename_start_pos;
    char* filename;
    while (pos < arch_size) {
        char_buffer = ReadArch(this_arch, pos, len_file_name);
        pos += len_file_name;

        for (uint32_t i = 0; i < decoded_len_file_name; ++i) {
            if (char_buffer[i] != '*') {
                filename_start_pos = i;
                break;
            }
        }

        filename = new char[decoded_len_file_name - filename_start_pos + 1]{};
        for (uint32_t i = filename_start_pos; i < decoded_len_file_name; ++i) {
            filename[i - filename_start_pos] = char_buffer[i];
        }
        list.emplace_back(filename);

        delete[] filename;
        delete[] char_buffer;
        char_buffer = ReadArch(this_arch, pos, len_file_size);
        pos += len_file_size;

        next_file_size = 0;
        for (uint64_t i = 0; i < decoded_len_file_size; ++i) {
            for (uint8_t j = 0; j < 8; ++j) {
                next_file_size = (next_file_size << 1) | ((char_buffer[i] >> (7 - j)) & (uint8_t) 1);
            }
        }
        pos += next_file_size;

        delete[] char_buffer;
    }

    this_arch.close();
    return list;
}

void HamArc::HamArc::PrintList(const std::string &arch_name) const {
    std::vector<std::string> files_in_arch = List(arguments_.file);
    for (const std::string& cur_file_name: files_in_arch) {
        std::cout << cur_file_name << std::endl;
    }
}

void HamArc::HamArc::Append(const std::string& arch_name, const std::vector<std::string>& added_files, std::ios_base::openmode mode) {
    std::ofstream this_arch;
    OpenArch(this_arch, arch_name, mode);

    if (!this_arch) {
        return;
    }

    uint32_t len_file_name = ((kMaxFileName + arguments_.block_size - 1) / arguments_.block_size) * arguments_.block_size;
    uint32_t len_file_size = ((kMaxFileSize + arguments_.block_size - 1) / arguments_.block_size) * arguments_.block_size;

    char char_buffer;
    std::string formatted_filename;
    std::ifstream cur_file;

    uint64_t file_size;
    uint64_t formatted_file_size;

    for (const auto& file : added_files) {
        bool_buffer_size_ = 0;

        cur_file.open(file, std::ios::binary);
        if (!cur_file) {
            continue;
        }

        formatted_filename = std::string(len_file_name - file.length(), '*') + file;

        for (char c: formatted_filename) {
            CollectVector(c, this_arch);
        }

        file_size = GetFileSize(file);
        formatted_file_size = ((file_size + arguments_.block_size - 1) / arguments_.block_size) * arguments_.hamming_block_size;

        for (int64_t i = len_file_size - 1; i >= 0; --i) {
            if (i < 8) {
                CollectVector(static_cast<uint8_t>(formatted_file_size >> (i * 8)), this_arch);
            } else {
                CollectVector(0, this_arch);
            }
        }

        int num_of_bytes = 0;
        for (int i = 0; i < file_size; ++i) {
            cur_file.read(&char_buffer, 1);
            num_of_bytes++;
            CollectVector(char_buffer, this_arch);
        }
        if (bool_buffer_size_ != 0) {
            for (int i = bool_buffer_size_ * 8; i < arguments_.block_size * 8; ++i) {
                buffer_[i] = false;
            }
            PushBuffer(this_arch);
            bool_buffer_size_ = 0;
        }
        cur_file.close();
    }
    this_arch.close();
}

void HamArc::HamArc::Extract(const std::string& arch_name, const std::vector<std::string>& extracted_files) const {
    std::ifstream this_arch;
    OpenArch(this_arch, arch_name);

    if (!this_arch) {
        return;
    }

    uint64_t arch_size = GetArchSize(arch_name);

    uint64_t pos = 0;

    uint32_t len_file_name = ((kMaxFileName + arguments_.block_size - 1) / arguments_.block_size) * arguments_.hamming_block_size;
    uint32_t decoded_len_file_name = ((kMaxFileName + arguments_.block_size - 1) / arguments_.block_size) * arguments_.block_size;
    uint32_t len_file_size = ((kMaxFileSize + arguments_.block_size - 1) / arguments_.block_size) * arguments_.hamming_block_size;
    uint32_t decoded_len_file_size = ((kMaxFileSize + arguments_.block_size - 1) / arguments_.block_size) * arguments_.block_size;

    char* char_buffer;
    uint64_t next_file_size;

    uint64_t filename_start_pos;
    char* filename;

    std::ofstream new_file;
    while (pos < arch_size) {
        char_buffer = ReadArch(this_arch, pos, len_file_name);
        pos += len_file_name;

        for (uint32_t i = 0; i < decoded_len_file_name; ++i) {
            if (char_buffer[i] != '*') {
                filename_start_pos = i;
                break;
            }
        }
        filename = new char[decoded_len_file_name - filename_start_pos + 1]{};
        for (uint32_t i = filename_start_pos; i < decoded_len_file_name; ++i) {
            filename[i - filename_start_pos] = char_buffer[i];
        }


        bool is_in_extracted_files = IsContain(filename, extracted_files) || extracted_files.empty();


        if (is_in_extracted_files) {
            new_file.open(filename, std::ios::binary);
        }
        delete[] filename;

        delete[] char_buffer;
        char_buffer = ReadArch(this_arch, pos, len_file_size);
        pos += len_file_size;

        next_file_size = 0;
        for (uint64_t i = 0; i < decoded_len_file_size; ++i) {
            for (uint8_t j = 0; j < 8; ++j) {
                next_file_size = (next_file_size << 1) | ((char_buffer[i] >> (7 - j)) & (uint8_t) 1);
            }
        }

        delete[] char_buffer;


        for (uint64_t i = 0; i < next_file_size / arguments_.hamming_block_size - 1; ++i) {
            char_buffer = ReadArch(this_arch, pos, arguments_.hamming_block_size);

            if (is_in_extracted_files) {
                new_file.write(char_buffer, static_cast<int64_t>(arguments_.block_size));
            }

            pos += arguments_.hamming_block_size;

            delete[] char_buffer;
        }

        char_buffer = ReadArch(this_arch, pos, arguments_.hamming_block_size);

        if (is_in_extracted_files) {
            for (uint32_t i = 0; i < arguments_.block_size; ++i) {
                if (char_buffer[i] == 0) {
                    break;
                }
                new_file.write(char_buffer + i, 1);
            }
        }

        pos += arguments_.hamming_block_size;

        delete[] char_buffer;

        if (is_in_extracted_files) {
            new_file.close();
        }
    }

    this_arch.close();
}

void HamArc::HamArc::Erase(const std::string& arch_name, const std::vector<std::string>& deleted_files) {
    std::vector<std::string> all_files = List(arch_name);
    std::vector<std::string> saved_files;
    bool is_deleted;
    for (const std::string& file: all_files) {
        is_deleted = false;
        for (const std::string& deleted_file: deleted_files) {
            if (deleted_file == file) {
                is_deleted = true;
            }
        }
        if (!is_deleted) {
            saved_files.push_back(file);
        }
    }

    Extract(arch_name, saved_files);
    Append(arch_name, saved_files);
    DeleteFiles(saved_files);
}

void HamArc::HamArc::Concatenate(const std::string& arch_dest_name, const std::vector<std::string>& concatenated_archives) {
    std::vector<std::string> files_in_cur_arch;
    for (const std::string& cur_arch_name: concatenated_archives) {
        files_in_cur_arch = List(cur_arch_name);
        Extract(cur_arch_name, files_in_cur_arch);
        Append(arch_dest_name, files_in_cur_arch, std::ios::app);
        DeleteFiles(files_in_cur_arch);
    }
}

uint8_t HamArc::HamArc::CalculateParity(std::vector<bool> bitset, uint8_t bit_num) const {
    uint8_t sum = 0;
    for (int i = bit_num - 1; i < arguments_.hamming_block_size; i += bit_num * 2) {
        for (int j = 0; j < bit_num; j++) {
            if (i + j < arguments_.hamming_block_size && i + j != bit_num - 1) {
                sum ^= bitset[i + j];
            }
        }
    }
    return sum;
}

std::vector<bool> HamArc::HamArc::Encode(std::vector<bool> data) {
    std::vector<bool> bitset(arguments_.hamming_block_size, false);
    int j = 0;
    for (int i = 0; i < arguments_.hamming_block_size; i++) {
        if ((i & (i + 1)) == 0) {
            bitset[i] = false;
        } else {
            bitset[i] = data[j];
            ++j;
        }
    }

    for (int i = 0; i < arguments_.hamming_block_size - arguments_.block_size; ++i) {
        bitset[(1 << i) - 1] = CalculateParity(bitset, (1 << i));
    }

    return bitset;
}

std::vector<bool> HamArc::HamArc::Decode(std::vector<bool> data) const {
    std::vector<bool> bitset(arguments_.block_size, false);

    uint64_t sum_of_wrong_bits = 0;

    for (int i = 0; i < arguments_.hamming_block_size - arguments_.block_size; ++i) {
        if (data[(1 << i) - 1] != CalculateParity(data, (1 << i))) {
            sum_of_wrong_bits += (1 << i);
        }
    }

    if (sum_of_wrong_bits - 1 >= 0 && sum_of_wrong_bits - 1 < arguments_.hamming_block_size) {
        data[sum_of_wrong_bits - 1] = !data[sum_of_wrong_bits - 1];
    }

    int j = 0;
    for (int i = 0; i < arguments_.hamming_block_size; i++) {
        if ((i & (i + 1)) != 0) {
            bitset[j] = data[i];
            ++j;
        }
    }

    return bitset;
}

void HamArc::HamArc::CollectVector(uint8_t data, std::ofstream& arch_name) {
    for (int j = bool_buffer_size_ * 8; j < (bool_buffer_size_ + 1) * 8; ++j) {
        buffer_[j] = data >> (7 - (j - bool_buffer_size_ * 8)) & (uint8_t) 1;
    }
    ++bool_buffer_size_;
    if (bool_buffer_size_ == arguments_.block_size) {
        PushBuffer(arch_name);
        bool_buffer_size_ = 0;
    }
}

void HamArc::HamArc::PushBuffer(std::ofstream& arch_name) {
    std::vector<bool> block(arguments_.block_size, false);
    std::vector<bool> encoding_block(arguments_.hamming_block_size, false);
    std::vector<bool> encoding_buffer(arguments_.hamming_block_size * 8, false);

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < arguments_.block_size; ++j) {
            block[j] = buffer_[i * arguments_.block_size + j];
        }
        encoding_block = Encode(block);
        for (int j = 0; j < arguments_.hamming_block_size; ++j) {
            encoding_buffer[i * arguments_.hamming_block_size + j] = encoding_block[j];
        }
    }

    uint8_t next_byte = 0;

    for (int i = 0; i < arguments_.hamming_block_size; ++i) {
        for (int j = 0; j < 8; ++j) {
            next_byte = (next_byte << (uint8_t)1) | (uint8_t)encoding_buffer[i * 8 + j];
        }
        arch_name << next_byte;
        next_byte = 0;
    }
}

char* HamArc::HamArc::ReadArch(std::ifstream& arch, uint32_t pos, uint32_t len) const {
    uint32_t decoded_len = len / arguments_.hamming_block_size * arguments_.block_size;

    char* dest = new char[decoded_len]{};

    std::vector<bool> line(8 * len, false);

    std::vector<bool> next_block(arguments_.hamming_block_size, false);

    std::vector<bool> decoded_next_block(arguments_.block_size, false);

    char* char_buffer = new char[len]{};

    std::vector<bool> decoded_line(8 * decoded_len, false);

    arch.seekg(pos, std::ios::beg);
    arch.read(char_buffer, len);

    for (int i = 0; i < len; ++i) {
        for (int j = 0; j < 8 ; ++j) {
            line[i * 8 + j] = (char_buffer[i] >> (7 - j)) & (uint8_t)1;
        }
    }

    delete[] char_buffer;

    for (int i = 0; i < len * 8 / arguments_.hamming_block_size; ++i) {
        for (int j = 0; j < arguments_.hamming_block_size ; ++j) {
            next_block[j] = line[i * arguments_.hamming_block_size + j];
        }
        decoded_next_block = Decode(next_block);
        for (int j = 0; j < arguments_.block_size ; ++j) {
            decoded_line[i * arguments_.block_size + j] = decoded_next_block[j];
        }
    }

    for (int i = 0; i < decoded_len; ++i) {
        dest[i] = 0;
        for (int j = 0; j < 8; ++j) {
            dest[i] = static_cast<char>((dest[i] << (uint8_t) 1) | decoded_line[i * 8 + j]);
        }
    }

    return dest;
}

void HamArc::HamArc::OpenArch(std::ofstream& outfile, const std::string_view& arch_name, std::ios_base::openmode mode) {
    if (arch_name.length() > 3 && arch_name.substr(arch_name.length() - 4, 4) == ".haf") {
        if (mode == std::ios::app) {
            outfile.open(std::string(arch_name), std::ios::binary | std::ios::app);
            return;
        }
        outfile.open(std::string(arch_name), std::ios::binary);
        return;
    }
    if (mode == std::ios::app) {
        outfile.open(std::string(arch_name) + ".haf", std::ios::binary | std::ios::app);
        return;
    }
    outfile.open(std::string(arch_name) + ".haf", std::ios::binary);
}

void HamArc::HamArc::OpenArch(std::ifstream& infile, const std::string_view& arch_name, std::ios_base::openmode mode) {
    if (arch_name.length() > 3 && arch_name.substr(arch_name.length() - 4, 4) == ".haf") {
        if (mode == std::ios::app) {
            infile.open(std::string(arch_name), std::ios::binary | std::ios::app);
            return;
        }
        infile.open(std::string(arch_name), std::ios::binary);
        return;
    }
    if (mode == std::ios::app) {
        infile.open(std::string(arch_name) + ".haf", std::ios::binary | std::ios::app);
        return;
    }
    infile.open(std::string(arch_name) + ".haf", std::ios::binary);
}

std::fstream::pos_type HamArc::HamArc::GetFileSize(const std::string& file_name) {
    std::fstream given_file(file_name, std::ios::binary | std::ios::in | std::ios::ate);
    if (given_file) {
        std::fstream::pos_type size = given_file.tellg();
        return size;
    } else {
        return 0;
    }
}

std::fstream::pos_type HamArc::HamArc::GetArchSize(const std::string_view& arch_name) {
    std::ifstream given_file;
    if (arch_name.length() > 3 && arch_name.substr(arch_name.length() - 4, 4) == ".haf") {
        given_file.open(std::string(arch_name), std::ios::binary | std::ios::ate);
    } else {
        given_file.open(std::string(arch_name) + ".haf", std::ios::binary | std::ios::ate);
    }
    if (given_file) {
        std::fstream::pos_type size = given_file.tellg();
        return size;
    } else {
        return 0;
    }
}

bool HamArc::HamArc::IsContain(const std::string &file_name, const std::vector<std::string>& files) {
    bool is_contain = false;
    for (const std::string& file: files) {
        if (file_name == file) {
            is_contain = true;
        }
    }
    return is_contain;
}

void HamArc::HamArc::DeleteFiles(const std::vector<std::string>& files) {
    for (const std::string& file: files) {
        remove(file.c_str());
    }
}
